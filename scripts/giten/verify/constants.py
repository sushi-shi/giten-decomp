"""giten.verify.constants - AST-backed constants and macro-spelling censuses.

This is deliberately a standalone audit rather than a default build tier: it
parses every project translation unit.  The report is derived under build/gen
and separates all genuinely numeric source spellings from the small set whose
context proves a semantic replacement:

  * integer zero implicitly converted to a pointer -> NULL
  * integer zero/one used as bool, Win32 BOOL, or project b32 -> false/true
  * integer equality whose other direct operand is an enum with one uniquely
    named value -> member

Everything else remains a review row.  AST-derived review groups separate call
arguments, bitwise/packing expressions, comparisons, arithmetic, array access,
and initializer payloads without claiming a semantic replacement.  In
particular, the scanner never calls an integer status, index, serialized width,
mask, table payload, or arithmetic identity a boolean merely because its value
is zero or one.

The open floor counts only sites with no matching work-list row.  A matched
site may still have a deferred identity; the kept-site report preserves its
ledger reason, and the summary counts deferred and any-value matches.

    giten verify constants             # census + derived TSV
    giten verify constants -v          # print every proven replacement
    giten verify constants --fix       # apply untracked proven replacements
    giten verify constants --gate      # reject untracked/proven and stale rows
    giten verify constants --deferred-list # kept identity TODO sites
    giten verify constants --macro-list # written macro replacement literals
"""

from __future__ import annotations

import argparse
import hashlib
import json
import multiprocessing
import re
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from dataclasses import asdict, dataclass
from pathlib import Path

from giten.core.paths import BUILD, REPO
from giten.core.tsv import write_text
from giten.verify.constant_context import _contains as _cursor_contains
from giten.verify.constant_context import _same_expression as _same_cursor
from giten.verify.srcscan import blank_comments


CDB = BUILD / "clangd/compile_commands.json"
REPORT = BUILD / "gen/bare_constants.tsv"
MACRO_REPORT = BUILD / "gen/macro_literals.tsv"
KEPT_REPORT = BUILD / "gen/constants_kept.tsv"
_NUMBER = re.compile(rb"(?:0[xX][0-9A-Fa-f]+|[0-9]+)(?:[uUlL]*)(?![A-Za-z0-9_.])")
_FLOAT = re.compile(rb"(?:[0-9]+\.[0-9]*|\.[0-9]+)(?:[eE][-+]?[0-9]+)?[fFlL]?"
                    rb"|[0-9]+[eE][-+]?[0-9]+[fFlL]?")
_SUFFIX = re.compile(r"[uUlL]+$")
_BOOLEAN_TYPE_SPELLINGS = {"BOOL", "b16", "b32"}
_LEGACY_BOOLEAN = re.compile(r"\b(?:FALSE|TRUE)\b")
_STRING = re.compile(r'"(?:\\.|[^"\\\n])*"')
_CHAR = re.compile(r"'(?:\\.|[^'\\\n])*'")
_SOURCE_EXTENSIONS = {".c", ".cpp", ".cc", ".cxx", ".h", ".hpp", ".inl", ".inc"}
_MACRO_DEFINE = re.compile(rb"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)\b")


@dataclass(frozen=True)
class Site:
    file: str
    line: int
    column: int
    offset: int
    function: str
    scope: str
    spelling: str
    value: int | None
    classification: str
    replacement: str
    context_type: str
    review_group: str
    review_context: str
    reason: str
    context_key: str = ""
    context_label: str = ""
    macro_definition: str = ""
    macro_condition: str = ""
    macro_occurrence: int = 0
    view: str = "retail"

    @property
    def proven(self) -> bool:
        return self.classification in {"null-pointer", "boolean", "enum"}


def _flags(entry: dict) -> list[str]:
    args = list(entry.get("arguments") or entry["command"].split())
    src = entry["file"]
    out = ["--driver-mode=cl"]
    for arg in args[1:]:
        if arg == "/c" or arg == src or arg.endswith(src):
            continue
        out.append(arg)
    return out


def _require_cl_mode(args: list[str]) -> None:
    if "--driver-mode=cl" not in args:
        raise RuntimeError("constant audit requires --driver-mode=cl; without "
                           "it libclang silently misreads /imsvc and returns "
                           "a false-low census")


def _source_path(entry: dict, repo: Path) -> Path:
    path = Path(entry["file"])
    if not path.is_absolute():
        path = Path(entry.get("directory") or repo) / path
    return path.resolve()


def _raw_number(path: Path, offset: int, cache: dict[Path, bytes],
                floating: bool = False):
    raw = cache.setdefault(path, path.read_bytes())
    if offset < 0 or offset >= len(raw):
        return None
    if offset and (chr(raw[offset - 1]).isalnum() or raw[offset - 1] in b"_."):
        return None
    if floating:
        match = _FLOAT.match(raw, offset)
        return (match.group().decode("ascii"), None) if match else None
    match = _NUMBER.match(raw, offset)
    if match is None:
        return None
    spelling = match.group().decode("ascii")
    body = _SUFFIX.sub("", spelling)
    try:
        value = int(body, 0)
    except ValueError:
        value = None
    return spelling, value


def _argument_number(cidx, literal, cache, *, floating=False):
    """Recover a written macro argument without counting replacement text."""
    from ctypes import byref, c_uint

    file_pointer = cidx.c_object_p()
    line, column, offset = c_uint(), c_uint(), c_uint()
    cidx.conf.lib.clang_getSpellingLocation(
        literal.location, byref(file_pointer), byref(line), byref(column), byref(offset))
    if not file_pointer:
        return None
    source = Path(str(cidx.File(file_pointer))).resolve()
    number = _raw_number(source, offset.value, cache, floating=floating)
    if number is None:
        return None
    data = cache[source]
    start = data.rfind(b"\n", 0, offset.value) + 1
    while start:
        previous_end = start - 1
        previous_start = data.rfind(b"\n", 0, previous_end) + 1
        if not data[previous_start:previous_end].rstrip().endswith(b"\\"):
            break
        start = previous_start
    if _MACRO_DEFINE.match(data[start:]):
        return None
    return source, line.value, column.value, offset.value, number


def macro_body_literals(*, repo: Path = REPO) -> list[Site]:
    """Written numbers in #define bodies, including unexpanded macros.
    Work on latin-1-decoded bytes so spelling offsets remain exact."""
    sites = []
    snapshots = {}
    paths = []
    for root_name in ("src", "include"):
        root = repo / root_name
        if not root.is_dir():
            raise RuntimeError(f"missing source tree for macro literal census: {root}")
        paths.extend(path for path in root.rglob("*")
                     if path.is_file() and path.suffix in _SOURCE_EXTENSIONS)
    for path in sorted(paths):
        try:
            raw = path.read_bytes()
        except OSError as exc:
            raise RuntimeError(f"cannot read {path}: {exc}") from exc
        snapshots[path] = hashlib.sha256(raw).digest()
        code = blank_comments(raw.decode("latin1"))
        code = _STRING.sub(lambda m: " " * len(m.group()), code)
        code = _CHAR.sub(lambda m: " " * len(m.group()), code)
        lines = code.encode("latin1").splitlines(keepends=True)
        offsets = []
        offset = 0
        for line in lines:
            offsets.append(offset)
            offset += len(line)
        i = 0
        conditions = []
        while i < len(lines):
            directive = re.match(rb"^[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b(.*)", lines[i])
            if directive:
                command, expression = (part.decode("latin1").strip() for part in directive.groups())
                while expression.endswith("\\") and i + 1 < len(lines):
                    i += 1
                    expression = expression[:-1] + " " + lines[i].decode("latin1").strip()
                if command in ("if", "ifdef", "ifndef"):
                    conditions.append([f"{command} {expression}".rstrip()])
                elif command in ("elif", "else") and conditions:
                    conditions[-1].append(f"{command} {expression}".rstrip())
                elif command == "endif" and conditions:
                    conditions.pop()
            match = _MACRO_DEFINE.match(lines[i])
            if match is None:
                i += 1
                continue
            end = i
            while lines[end].rstrip(b"\r\n").rstrip().endswith(b"\\"):
                end += 1
                if end >= len(lines):
                    raise RuntimeError(f"{path}: unterminated macro continuation")
            body = b"".join(lines[i:end + 1])
            name = match.group(1).decode("ascii")
            from giten.verify.macro_reviews import definition_digest
            written = raw[offsets[i]:offsets[end] + len(lines[end])].decode("latin1")
            condition = " / ".join(" | ".join(branches) for branches in conditions)
            definition = definition_digest(written, condition)
            occurrence = 0
            kind = "object-like"
            pos = match.end()
            if pos < len(body) and body[pos] == ord("("):
                kind = "function-like"
                depth, close = 0, -1
                for param_pos in range(pos, len(body)):
                    if body[param_pos] == ord("("):
                        depth += 1
                    elif body[param_pos] == ord(")"):
                        depth -= 1
                        if depth == 0:
                            close = param_pos
                            break
                if close < 0:
                    raise RuntimeError(f"{path}:{i + 1}: unterminated macro parameters")
                pos = close + 1
            while pos < len(body):
                previous = body[pos - 1] if pos else 0
                if chr(previous).isalnum() or previous in b"_.":
                    pos += 1
                    continue
                floating = _FLOAT.match(body, pos)
                integer = _NUMBER.match(body, pos)
                number = floating or integer
                if number is None:
                    pos += 1
                    continue
                spelling = number.group().decode("ascii")
                value = None
                if floating is None:
                    try:
                        value = int(_SUFFIX.sub("", spelling), 0)
                    except ValueError:
                        pass
                start = pos
                if pos and body[pos - 1] == ord("-") and (
                        pos < 2 or body[pos - 2] != ord("-")):
                    start -= 1
                    spelling = "-" + spelling
                    if value is not None:
                        value = -value
                absolute = offsets[i] + start
                line = i + body[:start].count(b"\n") + 1
                column = start - body.rfind(b"\n", 0, start)
                occurrence += 1
                sites.append(Site(
                    str(path.relative_to(repo)), line, column, absolute,
                    name, "macro-body", spelling, value, "review", "", kind,
                    "macro-body", name,
                    "written literal in macro replacement list",
                    macro_definition=definition, macro_condition=condition,
                    macro_occurrence=occurrence, view="written"))
                pos = number.end()
            i = end + 1
    current_paths = set()
    for root_name in ("src", "include"):
        root = repo / root_name
        if root.is_dir():
            current_paths.update(path for path in root.rglob("*")
                                 if path.is_file() and path.suffix in _SOURCE_EXTENSIONS)
    if current_paths != set(paths):
        raise RuntimeError("source file set changed during macro literal census; rerun")
    for path, digest in snapshots.items():
        try:
            current_digest = hashlib.sha256(path.read_bytes()).digest()
        except OSError as exc:
            raise RuntimeError(f"cannot re-read {path}: {exc}") from exc
        if current_digest != digest:
            raise RuntimeError(f"{path}: changed during macro literal census; rerun")
    return sites


def write_macro_report(path: Path, sites: list[Site]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = ["file\tline\tcolumn\toffset\tmacro\tkind\tspelling\tvalue\tdefinition\tcondition\toccurrence"]
    for site in sites:
        lines.append("\t".join((site.file, str(site.line), str(site.column),
                                str(site.offset), site.function, site.context_type,
                                site.spelling,
                                "" if site.value is None else str(site.value),
                                site.macro_definition, site.macro_condition,
                                str(site.macro_occurrence))))
    write_text(path, "\n".join(lines) + "\n")


def macro_summary(sites: list[Site]) -> str:
    kinds = Counter(site.context_type for site in sites)
    return (f"{len(sites)} written macro literal(s): "
            f"{kinds['function-like']} function-like, "
            f"{kinds['object-like']} object-like")


def _scope(cidx, stack) -> tuple[str, str]:
    function_kinds = {
        cidx.CursorKind.FUNCTION_DECL,
        cidx.CursorKind.CXX_METHOD,
        cidx.CursorKind.CONSTRUCTOR,
        cidx.CursorKind.DESTRUCTOR,
        cidx.CursorKind.CONVERSION_FUNCTION,
        cidx.CursorKind.FUNCTION_TEMPLATE,
    }
    function = next((node for node in reversed(stack)
                     if node.kind in function_kinds), None)
    if any(node.kind == cidx.CursorKind.ENUM_DECL for node in stack):
        return "named-enum-definition", function.spelling if function else ""
    if function is not None:
        parent = function.semantic_parent
        if parent is not None and parent.kind in (cidx.CursorKind.CLASS_DECL,
                                                  cidx.CursorKind.STRUCT_DECL):
            return "function-body", f"{parent.spelling}::{function.spelling}"
        return "function-body", function.spelling
    variable = next((node for node in reversed(stack)
                     if node.kind == cidx.CursorKind.VAR_DECL), None)
    if variable is not None:
        return "data-initializer-or-extent", variable.spelling
    record = next((node for node in reversed(stack)
                   if node.kind in (cidx.CursorKind.STRUCT_DECL,
                                    cidx.CursorKind.UNION_DECL,
                                    cidx.CursorKind.CLASS_DECL)), None)
    if any(node.kind == cidx.CursorKind.FIELD_DECL for node in stack):
        return "field-or-class-extent", record.spelling if record is not None else ""
    return "other-declaration", ""


def _explicit_cast_ancestor(cidx, stack) -> bool:
    kinds = {
        cidx.CursorKind.CSTYLE_CAST_EXPR,
        cidx.CursorKind.CXX_STATIC_CAST_EXPR,
        cidx.CursorKind.CXX_REINTERPRET_CAST_EXPR,
        cidx.CursorKind.CXX_CONST_CAST_EXPR,
        cidx.CursorKind.CXX_DYNAMIC_CAST_EXPR,
        cidx.CursorKind.CXX_FUNCTIONAL_CAST_EXPR,
    }
    transparent = {
        cidx.CursorKind.PAREN_EXPR,
        cidx.CursorKind.UNEXPOSED_EXPR,
        cidx.CursorKind.UNARY_OPERATOR,
    }
    for node in reversed(stack):
        if node.kind in transparent:
            continue
        return node.kind in kinds
    return False


def _enum_values(cidx, root) -> dict[str, dict[int, set[str]]]:
    out: dict[str, dict[int, set[str]]] = {}
    for node in root.walk_preorder():
        if node.kind != cidx.CursorKind.ENUM_CONSTANT_DECL:
            continue
        parent = node.semantic_parent
        if parent is None or not parent.spelling:
            continue
        out.setdefault(parent.spelling, {}).setdefault(node.enum_value, set()).add(
            node.spelling)
    return out


def _comparison_sibling(cidx, literal, stack):
    """Return the other direct operand of an equality containing *literal*.

    Parentheses and Clang's implicit-expression wrappers do not change which
    operand owns the literal.  Any real expression on the path does: a zero in
    ``LoadConfig(kind) == 0`` is a call argument, not an equality operand.
    """
    transparent = {
        cidx.CursorKind.PAREN_EXPR,
        cidx.CursorKind.UNEXPOSED_EXPR,
        cidx.CursorKind.UNARY_OPERATOR,
    }
    for pos in range(len(stack) - 1, -1, -1):
        binary = stack[pos]
        if binary.kind != cidx.CursorKind.BINARY_OPERATOR:
            continue
        path = stack[pos + 1:]
        if any(node.kind not in transparent for node in path):
            return None
        if binary.spelling not in ("==", "!="):
            return None
        owner = path[0] if path else literal
        children = list(binary.get_children())
        if len(children) != 2:
            return None
        if _same_cursor(children[0], owner):
            return children[1]
        if _same_cursor(children[1], owner):
            return children[0]
        return None
    return None


def _direct_operand_type(cidx, operand):
    """Recover an operand's semantic type without entering its subexpressions."""
    transparent = {
        cidx.CursorKind.PAREN_EXPR,
        cidx.CursorKind.UNEXPOSED_EXPR,
    }
    node = operand
    while True:
        ty = node.type
        canonical = ty.get_canonical()
        if (canonical.kind in (cidx.TypeKind.ENUM, cidx.TypeKind.BOOL)
                or _type_spelling(ty) in _BOOLEAN_TYPE_SPELLINGS):
            return ty
        if node.kind not in transparent:
            return ty
        children = list(node.get_children())
        if len(children) != 1:
            return ty
        node = children[0]


def _binary_enum_context(cidx, literal, stack, enum_values):
    sibling = _comparison_sibling(cidx, literal, stack)
    if sibling is None:
        return None
    ty = _direct_operand_type(cidx, sibling)
    canonical = ty.get_canonical()
    if canonical.kind == cidx.TypeKind.ENUM:
        spelling = ty.spelling or canonical.spelling
        return spelling, enum_values.get(spelling, {})
    return None


def _binary_bool_context(cidx, literal, stack):
    sibling = _comparison_sibling(cidx, literal, stack)
    if sibling is None:
        return None
    ty = _direct_operand_type(cidx, sibling)
    if _semantic_type_role(cidx, ty) == "boolean":
        return ty.spelling or "bool"
    return None


def _type_spelling(ty) -> str:
    return re.sub(r"\b(?:const|volatile)\b", "", ty.spelling).strip()


def _semantic_type_role(cidx, ty):
    canonical = ty.get_canonical()
    if canonical.kind in (cidx.TypeKind.POINTER, cidx.TypeKind.MEMBERPOINTER):
        return "pointer"
    if (canonical.kind == cidx.TypeKind.BOOL
            or _type_spelling(ty) in _BOOLEAN_TYPE_SPELLINGS):
        return "boolean"
    return None


def _typed_value_classification(cidx, value, ty, null_available, reason,
                                enum_values=None):
    canonical = ty.get_canonical()
    if (enum_values is not None and value is not None
            and canonical.kind == cidx.TypeKind.ENUM):
        spelling = canonical.spelling.replace("enum ", "")
        names = enum_values.get(spelling, {}).get(value, set())
        if len(names) == 1:
            return ("enum", next(iter(names)), spelling,
                    f"{reason} is {spelling}; value has one enumerator")
    role = _semantic_type_role(cidx, ty)
    if value == 0 and role == "pointer":
        if not null_available:
            return ("numeric", "", ty.spelling,
                    "pointer context, but NULL is not visible in this TU")
        return "null-pointer", "NULL", ty.spelling, reason
    if value in (0, 1) and role == "boolean":
        return ("boolean", "true" if value else "false", ty.spelling or "bool",
                reason)
    return None


def _direct_value_path(cidx, node, literal, stack) -> bool:
    """Whether *literal* is the value of *node*, not nested computation/input."""
    if _same_cursor(node, literal):
        return True
    if not _cursor_contains(node, literal, stack):
        return False
    transparent = {
        cidx.CursorKind.PAREN_EXPR,
        cidx.CursorKind.UNEXPOSED_EXPR,
        cidx.CursorKind.UNARY_OPERATOR,
    }
    if node.kind in transparent:
        children = list(node.get_children())
        return len(children) == 1 and _direct_value_path(cidx, children[0], literal, stack)
    if node.kind == cidx.CursorKind.CONDITIONAL_OPERATOR:
        children = list(node.get_children())
        if len(children) != 3 or _cursor_contains(children[0], literal, stack):
            return False
        return any(_cursor_contains(branch, literal, stack)
                   and _direct_value_path(cidx, branch, literal, stack)
                   for branch in children[1:])
    return False


def _expected_semantic_context(cidx, literal, stack):
    """Return the expected type when the literal is a direct semantic value."""
    for pos in range(len(stack) - 1, -1, -1):
        node = stack[pos]
        if node.kind == cidx.CursorKind.CONDITIONAL_OPERATOR:
            if _direct_value_path(cidx, node, literal, stack):
                return node.type, "conditional result"
            return None

        if node.kind == cidx.CursorKind.CALL_EXPR:
            args = list(node.get_arguments())
            target = node.referenced
            params = list(target.get_arguments()) if target is not None else []
            for index, arg in enumerate(args):
                if (_cursor_contains(arg, literal, stack)
                        and _direct_value_path(cidx, arg, literal, stack)):
                    if index < len(params):
                        return params[index].type, f"argument {index + 1} type"
                    return None
            return None

        if node.kind == cidx.CursorKind.RETURN_STMT:
            children = list(node.get_children())
            if len(children) != 1 or not _direct_value_path(cidx, children[0], literal, stack):
                return None
            function_kinds = {
                cidx.CursorKind.FUNCTION_DECL,
                cidx.CursorKind.CXX_METHOD,
                cidx.CursorKind.CONVERSION_FUNCTION,
                cidx.CursorKind.FUNCTION_TEMPLATE,
            }
            function = next((owner for owner in reversed(stack[:pos])
                             if owner.kind in function_kinds), None)
            if function is not None:
                return function.result_type, "function return type"
            return None

        if node.kind in (cidx.CursorKind.VAR_DECL,
                          cidx.CursorKind.PARM_DECL,
                          cidx.CursorKind.FIELD_DECL):
            children = [child for child in node.get_children()
                        if _cursor_contains(child, literal, stack)]
            if any(_direct_value_path(cidx, child, literal, stack) for child in children):
                return node.type, "declared initializer type"
            return None

        if node.kind == cidx.CursorKind.BINARY_OPERATOR and node.spelling == "=":
            children = list(node.get_children())
            if (len(children) == 2 and _cursor_contains(children[1], literal, stack)
                    and _direct_value_path(cidx, children[1], literal, stack)):
                return children[0].type, "assignment target type"
            return None
    return None


def _case_subject_type(cidx, stack):
    """The type of the switch subject when the literal is a case label."""
    transparent = {cidx.CursorKind.PAREN_EXPR, cidx.CursorKind.UNEXPOSED_EXPR,
                   cidx.CursorKind.UNARY_OPERATOR}
    for pos in range(len(stack) - 1, -1, -1):
        node = stack[pos]
        if node.kind in transparent:
            continue
        if node.kind != cidx.CursorKind.CASE_STMT:
            return None
        switch = next((n for n in reversed(stack[:pos])
                       if n.kind == cidx.CursorKind.SWITCH_STMT), None)
        if switch is None:
            return None
        parts = list(switch.get_children())
        if not parts:
            return None
        subject = parts[0]
        while subject.kind in (cidx.CursorKind.UNEXPOSED_EXPR, cidx.CursorKind.PAREN_EXPR):
            inner = list(subject.get_children())
            if not inner:
                break
            subject = inner[0]
        return subject.type
    return None


def _classify(cidx, literal, stack, value, enum_values, null_available):
    if _explicit_cast_ancestor(cidx, stack):
        return "numeric", "", "", "explicit conversion is an ingest boundary"

    parent = stack[-1] if stack else None
    if parent is not None and parent.kind == cidx.CursorKind.UNEXPOSED_EXPR:
        typed = _typed_value_classification(
            cidx, value, parent.type, null_available, "implicit conversion")
        if typed is not None:
            return typed

    bool_type = _binary_bool_context(cidx, literal, stack)
    if value in (0, 1) and bool_type:
        return ("boolean", "true" if value else "false", bool_type,
                "equality with a bool operand")

    enum_context = _binary_enum_context(cidx, literal, stack, enum_values)
    if enum_context is not None and value is not None:
        enum_type, values = enum_context
        names = values.get(value, set())
        if len(names) == 1:
            name = next(iter(names))
            return ("enum", name, enum_type,
                    f"equality with {enum_type}; value has one enumerator")
        if len(names) > 1:
            return ("numeric", "", enum_type,
                    f"{enum_type} value has aliases: {', '.join(sorted(names))}")

    case_type = _case_subject_type(cidx, stack)
    if case_type is not None and value is not None:
        typed = _typed_value_classification(
            cidx, value, case_type, null_available, "switch subject", enum_values)
        if typed is not None and typed[0] == "enum":
            return typed

    expected = _expected_semantic_context(cidx, literal, stack)
    if expected is not None:
        ty, reason = expected
        typed = _typed_value_classification(
            cidx, value, ty, null_available, reason, enum_values)
        if typed is not None:
            return typed

    return "numeric", "", "", "no uniquely typed semantic replacement"


def _call_argument_context(cidx, literal, stack):
    for node in reversed(stack):
        if node.kind != cidx.CursorKind.CALL_EXPR:
            continue
        args = list(node.get_arguments())
        for index, arg in enumerate(args):
            if not _cursor_contains(arg, literal, stack):
                continue
            target = node.referenced
            name = ""
            if target is not None:
                name = target.displayname or target.spelling
            if not name:
                name = node.displayname or node.spelling or "<indirect-call>"
            return f"{name} argument {index + 1}"
    return None


def _expr_name(cidx, node) -> str:
    """A short name for an operand: a variable or member, a call's callee
    with (), an array's name with [], else ''."""
    while node is not None and node.kind in (cidx.CursorKind.UNEXPOSED_EXPR,
                                             cidx.CursorKind.PAREN_EXPR):
        inner = list(node.get_children())
        node = inner[0] if inner else None
    if node is None:
        return ""
    if node.kind in (cidx.CursorKind.MEMBER_REF_EXPR, cidx.CursorKind.DECL_REF_EXPR):
        return node.spelling
    if node.kind == cidx.CursorKind.CALL_EXPR:
        return f"{node.spelling}()" if node.spelling else ""
    if node.kind == cidx.CursorKind.ARRAY_SUBSCRIPT_EXPR:
        base = _subscript_base(cidx, node)
        return f"{base}[]" if base else ""
    if node.kind == cidx.CursorKind.UNARY_OPERATOR:
        inner = list(node.get_children())
        return _expr_name(cidx, inner[0]) if inner else ""
    return ""


def _other_operand(cidx, binary, literal, stack) -> str:
    children = list(binary.get_children())
    if len(children) != 2:
        return ""
    other = children[1] if _cursor_contains(children[0], literal, stack) else children[0]
    return _expr_name(cidx, other)


def _nearest_expression_context(cidx, stack, literal=None):
    bitwise = {"&", "|", "^", "<<", ">>"}
    comparison = {"==", "!=", "<", "<=", ">", ">="}
    arithmetic = {"+", "-", "*", "/", "%"}
    for pos in range(len(stack) - 1, -1, -1):
        node = stack[pos]
        if node.kind == cidx.CursorKind.ARRAY_SUBSCRIPT_EXPR:
            return "array-index", f"array subscript {_subscript_base(cidx, node)}".rstrip()
        if node.kind == cidx.CursorKind.CASE_STMT:
            switch = next((n for n in reversed(stack[:pos])
                           if n.kind == cidx.CursorKind.SWITCH_STMT), None)
            subject = ""
            if switch is not None:
                parts = list(switch.get_children())
                subject = _expr_name(cidx, parts[0]) if parts else ""
            return "case-label", f"switch on {subject}".rstrip()
        if node.kind == cidx.CursorKind.RETURN_STMT:
            return "return", "return value"
        if node.kind == cidx.CursorKind.COMPOUND_ASSIGNMENT_OPERATOR:
            children = list(node.get_children())
            target = _expr_name(cidx, children[0]) if children else ""
            return "arithmetic", f"compound assignment to {target}".rstrip()
        if node.kind == cidx.CursorKind.VAR_DECL:
            return "store", f"initializer of {node.spelling}"
        if node.kind != cidx.CursorKind.BINARY_OPERATOR:
            continue
        other = _other_operand(cidx, node, literal, stack) if literal is not None else ""
        if node.spelling == "=":
            return "store", f"store to {other}".rstrip()
        if node.spelling in bitwise:
            return "bitwise-or-packing", f"operator {node.spelling} {other}".rstrip()
        if node.spelling in comparison:
            return "comparison-or-bound", f"operator {node.spelling} {other}".rstrip()
        if node.spelling in arithmetic:
            return "arithmetic", f"operator {node.spelling} {other}".rstrip()
    return None

def _subscript_base(cidx, node) -> str:
    """The name of the array an ARRAY_SUBSCRIPT_EXPR indexes (its member or
    variable), or '' when the base is not a plain name."""
    children = list(node.get_children())
    base = children[0] if children else None
    while base is not None and base.kind in (cidx.CursorKind.UNEXPOSED_EXPR,
                                             cidx.CursorKind.PAREN_EXPR,
                                             cidx.CursorKind.ARRAY_SUBSCRIPT_EXPR):
        inner = list(base.get_children())
        base = inner[0] if inner else None
    if base is not None and base.kind in (cidx.CursorKind.MEMBER_REF_EXPR,
                                          cidx.CursorKind.DECL_REF_EXPR):
        return base.spelling
    return ""


def _trivial_role(cidx, literal, stack) -> str:
    """The syntactic role of a 0/1/-1 in a function body, for review rows."""
    transparent = {cidx.CursorKind.PAREN_EXPR, cidx.CursorKind.UNEXPOSED_EXPR,
                   cidx.CursorKind.UNARY_OPERATOR}
    child = literal
    for node in reversed(stack):
        if node.kind in transparent:
            child = node
            continue
        kind = node.kind
        if kind == cidx.CursorKind.RETURN_STMT:
            return "return"
        if kind == cidx.CursorKind.CASE_STMT:
            return "case"
        if kind == cidx.CursorKind.VAR_DECL:
            return "initializer"
        if kind == cidx.CursorKind.FOR_STMT:
            parts = list(node.get_children())
            return "for-init" if parts and _cursor_contains(parts[0], literal, stack) \
                else "for-bound"
        if kind == cidx.CursorKind.COMPOUND_ASSIGNMENT_OPERATOR:
            return "compound-assignment"
        if kind == cidx.CursorKind.BINARY_OPERATOR:
            op = node.spelling
            if op == "=":
                loop = next((n for n in reversed(stack)
                             if n.kind == cidx.CursorKind.FOR_STMT), None)
                if loop is not None:
                    parts = list(loop.get_children())
                    if parts and _cursor_contains(parts[0], literal, stack):
                        return "for-init"
                return f"store {_other_operand(cidx, node, literal, stack)}".rstrip()
            if op in ("==", "!="):
                return f"equality {_other_operand(cidx, node, literal, stack)}".rstrip()
            if op in ("<", "<=", ">", ">="):
                return f"bound {_other_operand(cidx, node, literal, stack)}".rstrip()
            if op in ("+", "-", "*", "/", "%"):
                return "arithmetic"
            if op in ("&", "|", "^", "<<", ">>"):
                return "bitwise"
            if op in ("&&", "||"):
                return "condition"
            return f"operator {op}"
        if kind == cidx.CursorKind.CONDITIONAL_OPERATOR:
            return "conditional"
        if kind == cidx.CursorKind.ARRAY_SUBSCRIPT_EXPR:
            return f"array-index {_subscript_base(cidx, node)}".rstrip()
        if kind in (cidx.CursorKind.IF_STMT, cidx.CursorKind.WHILE_STMT,
                    cidx.CursorKind.DO_STMT):
            return "condition"
        return kind.name.lower()
    return "unresolved"


def _review_group(cidx, literal, stack, scope, value, classification):
    if classification in {"null-pointer", "boolean", "enum"}:
        return "existing-symbol", classification
    if scope == "named-enum-definition":
        return "named-definition", "enumerator value"
    if scope in {"data-initializer-or-extent", "field-or-class-extent"}:
        lists = [node for node in stack if node.kind == cidx.CursorKind.INIT_LIST_EXPR]
        if not lists:
            return "data-or-extent", "array extent"
        outer = lists[0]
        items = list(outer.get_children())
        if len(items) == 1 and value == 0 and len(lists) == 1:
            return "data-or-extent", "zero fill"
        return "data-or-extent", "table entry"
    if any(node.kind == cidx.CursorKind.INIT_LIST_EXPR for node in stack):
        return "initializer-payload", "initializer list"

    call = _call_argument_context(cidx, literal, stack)
    if call is not None:
        return "call-argument", call
    if scope == "function-body" and value in (-1, 0, 1):
        return "trivial-function-literal", f"{value} {_trivial_role(cidx, literal, stack)}"
    expression = _nearest_expression_context(cidx, stack, literal)
    if expression is not None:
        return expression
    return "unresolved", "no narrower AST context"


def _scan_entry(payload):
    entry, repo_text, view = payload
    repo = Path(repo_text)
    import clang.cindex as cidx
    from giten.verify.constant_context import semantic_context

    path = _source_path(entry, repo)
    if not path.is_file():
        return [], {}, (f"{path}: missing source in compile database; "
                    "regenerate it with `python3 -m giten.graph.compdb`")
    args = _flags(entry)
    if view == "fixed":
        args.append("/DGITEN_BUGFIX")
    try:
        _require_cl_mode(args)
    except RuntimeError as exc:
        return [], {}, f"{path}: {exc}"
    tu = None
    strict = False
    # The strict-enum view types domain-annotated storage, parameters and
    # returns with their enums, so literals meeting them can be named; a unit
    # that does not parse in it falls back to the retail view.
    for extra in (["/DGZ_STRICT_ENUMS"], []):
        try:
            candidate = cidx.Index.create().parse(
                str(path), args=args + extra,
                options=cidx.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD)
        except cidx.TranslationUnitLoadError as exc:
            return [], {}, f"{path}: libclang could not load TU: {exc}"
        errors = [d for d in candidate.diagnostics if d.severity >= cidx.Diagnostic.Error]
        if not errors:
            tu = candidate
            strict = bool(extra)
            break
    if tu is None:
        return [], {}, f"{path}: parse error: {errors[0]}"

    enum_values = _enum_values(cidx, tu.cursor)
    null_available = any(
        node.kind == cidx.CursorKind.MACRO_DEFINITION and node.spelling == "NULL"
        for node in tu.cursor.get_children())
    cache: dict[Path, bytes] = {}
    sites: list[Site] = []
    covered_files = {str(path.relative_to(repo))}
    location_files = {}

    def walk(node, stack=()):
        if node.location.file:
            name = node.location.file.name
            if name not in location_files:
                try:
                    located = Path(name).resolve().relative_to(repo)
                    location_files[name] = str(located) if located.parts[0] in ("src", "include") else ""
                except ValueError:
                    location_files[name] = ""
            if location_files[name]:
                covered_files.add(location_files[name])
        if (node.kind in (cidx.CursorKind.INTEGER_LITERAL,
                          cidx.CursorKind.FLOATING_LITERAL)
                and node.location.file):
            source = Path(node.location.file.name).resolve()
            try:
                rel = source.relative_to(repo)
            except ValueError:
                rel = None
            if rel is not None and rel.parts[0] in ("src", "include"):
                raw = _raw_number(
                    source, node.location.offset, cache,
                    floating=node.kind == cidx.CursorKind.FLOATING_LITERAL)
                line, column, offset = (node.location.line, node.location.column,
                                        node.location.offset)
                recovered_argument = False
                if raw is None:
                    argument = _argument_number(
                        cidx, node, cache,
                        floating=node.kind == cidx.CursorKind.FLOATING_LITERAL)
                    if argument is not None:
                        recovered_argument = True
                        source, line, column, offset, raw = argument
                        try:
                            rel = source.relative_to(repo)
                        except ValueError:
                            rel = None
                        if rel is None or rel.parts[0] not in ("src", "include"):
                            raw = None
                if raw is not None:
                    spelling, value = raw
                    site_null_available = null_available
                    if source.suffix.lower() in (".h", ".hpp", ".inl"):
                        site_null_available = bool(
                            re.search(rb"\bNULL\b", cache[source]))
                    if stack and stack[-1].kind == cidx.CursorKind.UNARY_OPERATOR:
                        unary = "".join(tok.spelling
                                        for tok in stack[-1].get_tokens())
                        if unary.startswith("-"):
                            value = -value if value is not None else None
                            spelling = "-" + spelling
                    scope, function = _scope(cidx, stack)
                    cls, repl, context, reason = _classify(
                        cidx, node, stack, value, enum_values,
                        site_null_available)
                    if recovered_argument and cls in {"null-pointer", "boolean", "enum"}:
                        cls, repl = "numeric", ""
                        reason = ("written macro argument: review every expansion "
                                  "before choosing a semantic replacement")
                    review_group, review_context = _review_group(
                        cidx, node, stack, scope, value, cls)
                    context_key, context_label = semantic_context(cidx, node, stack)
                    sites.append(Site(
                        str(rel), line, column, offset, function, scope, spelling, value,
                        cls, repl, context, review_group, review_context, reason,
                        context_key, context_label, view=view))
        for child in node.get_children():
            walk(child, stack + (node,))

    walk(tu.cursor)
    coverage = {"unit": str(path.relative_to(repo)), "view": view,
                "strict": strict, "files": sorted(covered_files)}
    return sites, coverage, None if strict or path.suffix == ".cpp" else f"RETAIL-VIEW {path} [{view}]"


def scan_entries(entries: list[dict], *, repo: Path = REPO, jobs: int = 1, view: str = "retail"):
    payloads = [(entry, str(repo.resolve()), view) for entry in entries]
    rows: dict[tuple[str, int], Site] = {}
    errors: list[str] = []
    coverage = []
    if jobs <= 1:
        results = map(_scan_entry, payloads)
    else:
        pool = ProcessPoolExecutor(max_workers=jobs)
        results = pool.map(_scan_entry, payloads)
    try:
        for sites, covered, error in results:
            if error and error.startswith("RETAIL-VIEW "):
                RETAIL_VIEW_UNITS.append(error[len("RETAIL-VIEW "):])
                error = None
            if error:
                errors.append(error)
                continue
            coverage.append(covered)
            for site in sites:
                key = (site.file, site.offset)
                old = rows.get(key)
                unavailable = "NULL is not visible" in site.reason
                old_unavailable = old is not None and "NULL is not visible" in old.reason
                if old is None or unavailable or (site.proven and not old.proven
                                                   and not old_unavailable):
                    rows[key] = site
    finally:
        if jobs > 1:
            pool.shutdown()
    scan.last_coverage = coverage
    return sorted(rows.values(), key=lambda x: (x.file, x.offset)), errors


def scan(*, cdb: Path = CDB, repo: Path = REPO, jobs: int = 1, view: str = "retail"):
    if not cdb.is_file():
        raise FileNotFoundError(
            f"{cdb}: no compile database; run `python3 -m giten.graph.compdb`")
    entries = []
    for entry in json.loads(cdb.read_text()):
        path = _source_path(entry, repo)
        try:
            rel = path.relative_to(repo.resolve())
        except ValueError:
            continue
        if rel.parts[0] == "src" and path.suffix in (".c", ".cpp"):
            entries.append(entry)
    if not entries:
        raise RuntimeError(f"{cdb}: no project C/C++ translation units")
    covered = {_source_path(entry, repo) for entry in entries}
    expected = {path.resolve() for path in (repo / "src").rglob("*")
                if path.is_file() and path.suffix in (".c", ".cpp")}
    missing = sorted(expected - covered)
    stale = sorted(covered - expected)
    if missing or stale:
        detail = ", ".join(str(path.relative_to(repo.resolve()))
                           for path in (missing + stale)[:8])
        raise RuntimeError(f"{cdb}: compile database misses {len(missing)} "
                           f"source unit(s) and lists {len(stale)} stale unit(s): "
                           f"{detail}; regenerate it with "
                           "`python3 -m giten.graph.compdb`")
    source_digests = {str(path.relative_to(repo)): hashlib.sha256(path.read_bytes()).hexdigest()
                      for root in (repo / "src", repo / "include") for path in root.rglob("*")
                      if path.is_file() and path.suffix in _SOURCE_EXTENSIONS | {".rc"}}
    sites, errors = scan_entries(entries, repo=repo, jobs=jobs, view=view)
    if any(not (repo / file).is_file()
           or hashlib.sha256((repo / file).read_bytes()).hexdigest() != digest
           for file, digest in source_digests.items()):
        errors.append("source changed during constants scan")
    scan.last_inputs = {"view": view, "sources": source_digests,
                        "compile_database": hashlib.sha256(cdb.read_bytes()).hexdigest(),
                        "coverage": getattr(scan, "last_coverage", [])}
    return sites, errors


def write_report(path: Path, sites: list[Site]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    fields = list(asdict(sites[0]).keys()) if sites else [
        "file", "line", "column", "offset", "function", "scope",
        "spelling", "value", "classification", "replacement",
        "context_type", "review_group", "review_context", "reason",
        "context_key", "context_label"]
    lines = ["\t".join(fields)]
    for site in sites:
        row = asdict(site)
        lines.append("\t".join("" if row[name] is None else str(row[name])
                               for name in fields))
    write_text(path, "\n".join(lines) + "\n")


def write_context_report(path: Path, sites: list[Site]) -> None:
    """Group occurrences by declaration identity, preserving operation roles."""
    from collections import defaultdict
    contexts = defaultdict(list)
    for site in sites:
        if is_counted(site) and site.context_key:
            contexts[site.context_key].append(site)
    lines = ["context_key\tcontext_label\tsites\tvalues\tlocations"]
    for key, members in sorted(contexts.items()):
        values = ";".join(sorted({site.spelling for site in members}))
        locations = ";".join(f"{site.file}:{site.line}:{site.column}" for site in members)
        lines.append("\t".join((key, members[0].context_label, str(len(members)),
                                values, locations)))
    write_text(path, "\n".join(lines) + "\n")


def findings(sites: list[Site]) -> list[str]:
    return [f"{site.file}:{site.line}:{site.column}: {site.spelling} -> "
            f"{site.replacement} ({site.reason})"
            for site in sites if site.proven]


def apply_proven(sites: list[Site], *, repo: Path = REPO) -> int:
    by_file: dict[str, list[Site]] = {}
    for site in sites:
        if site.proven:
            by_file.setdefault(site.file, []).append(site)
    applied = 0
    for rel, file_sites in sorted(by_file.items()):
        path = repo / rel
        raw = path.read_bytes()
        for site in sorted(file_sites, key=lambda item: item.offset, reverse=True):
            replacement = site.replacement.encode("ascii")
            start, digits = site.offset, site.spelling
            if digits.startswith("-"):
                # The literal's offset is its digits; the sign sits before it.
                digits = digits[1:]
                start = site.offset - 1
                while start > 0 and raw[start:start + 1] in (b" ", b"\t"):
                    start -= 1
                if raw[start:start + 1] != b"-":
                    raise RuntimeError(
                        f"{rel}:{site.line}:{site.column}: source changed since scan")
            end = site.offset + len(digits)
            if raw[site.offset:end] != digits.encode("ascii"):
                raise RuntimeError(
                    f"{rel}:{site.line}:{site.column}: source changed since scan")
            raw = raw[:start] + replacement + raw[end:]
            applied += 1
        path.write_bytes(raw)
    return applied


def legacy_boolean_spellings(*, repo: Path = REPO) -> list[str]:
    findings = []
    for root_name in ("include", "src"):
        root = repo / root_name
        if not root.is_dir():
            continue
        for path in sorted(root.rglob("*")):
            if not path.is_file() or path.suffix not in _SOURCE_EXTENSIONS:
                continue
            code = blank_comments(path.read_text(errors="ignore"))
            code = _STRING.sub(lambda match: " " * len(match.group()), code)
            code = _CHAR.sub(lambda match: " " * len(match.group()), code)
            for match in _LEGACY_BOOLEAN.finditer(code):
                line = code.count("\n", 0, match.start()) + 1
                column = match.start() - code.rfind("\n", 0, match.start())
                rel = path.relative_to(repo)
                findings.append(
                    f"{rel}:{line}:{column}: {match.group()} -> "
                    f"{'true' if match.group() == 'TRUE' else 'false'}")
    return findings


#: The work list: every numeric constant is open until it is spelled as a
#: name (an enumerator, a named macro, NULL, true/false) or a row here keeps
#: it numeric with the reason.
WORKLIST = REPO / "config/constants.tsv"

#: C units the last scan read in the retail view because the strict-enum view
#: does not parse (a declaration disagrees with its definition).
RETAIL_VIEW_UNITS: list[str] = []
OPEN_REPORT = BUILD / "gen/constants_open.tsv"
_WORKLIST_FIELDS = ("file", "owner", "spelling", "group", "detail", "reason")


@dataclass(frozen=True)
class Keep:
    line: int
    file: str
    owner: str
    spelling: str
    group: str
    detail: str
    reason: str
    view: str = "*"

    def matches(self, site: Site) -> bool:
        from fnmatch import fnmatchcase
        return (fnmatchcase(site.view, self.view)
                and fnmatchcase(site.file, self.file)
                and fnmatchcase(site.function, self.owner)
                and fnmatchcase(site.spelling, self.spelling)
                and fnmatchcase(site.review_group, self.group)
                and fnmatchcase(site.review_context, self.detail))


def load_worklist(path: Path = WORKLIST) -> tuple[list[Keep], int | None, list[str]]:
    """Kept rows, the committed floor of open constants, and format errors."""
    keeps: list[Keep] = []
    floor = None
    errors: list[str] = []
    if not path.is_file():
        return keeps, floor, errors
    for number, text in enumerate(path.read_text().splitlines(), 1):
        if not text.strip():
            continue
        if text.startswith("#"):
            parts = text[1:].split("\t")
            if parts[0].strip() == "floor" and len(parts) == 2:
                floor = int(parts[1])
            continue
        parts = text.split("\t")
        if len(parts) not in (len(_WORKLIST_FIELDS), len(_WORKLIST_FIELDS) + 1):
            errors.append(f"{path.name}:{number}: expected "
                          f"{len(_WORKLIST_FIELDS)} tab-separated fields "
                          "with an optional compilation view")
            continue
        keep = Keep(number, *parts)
        if keep.view not in ("*", "retail", "fixed"):
            errors.append(f"{path.name}:{number}: compilation view must be "
                          "retail, fixed, or *")
            continue
        if not keep.reason.strip() or keep.reason.strip() == "*":
            errors.append(f"{path.name}:{number}: a kept constant needs a reason")
            continue
        keeps.append(keep)
    return keeps, floor, errors


def is_counted(site: Site) -> bool:
    """Every numeric spelling counts except an enumerator's own value."""
    return site.scope != "named-enum-definition"


def open_sites(sites: list[Site], keeps: list[Keep]) -> tuple[list[Site], list[Keep]]:
    """Counted sites no row keeps, and the rows that keep nothing (stale)."""
    out, stale, _retained = classify_sites(sites, keeps)
    return out, stale


def classify_sites(sites: list[Site], keeps: list[Keep], *, view: str | None = None
                   ) -> tuple[list[Site], list[Keep], list[tuple[Site, Keep]]]:
    """Partition numeric sites into open and ledger-kept, retaining the reason."""
    used: set[int] = set()
    out: list[Site] = []
    retained: list[tuple[Site, Keep]] = []
    for site in sites:
        if not is_counted(site):
            continue
        keep = next((k for k in keeps if k.matches(site)), None)
        if keep is None:
            out.append(site)
        else:
            used.add(keep.line)
            retained.append((site, keep))
    views = {view} if view is not None else {site.view for site in sites}
    if not views:
        views = {"retail", "fixed"}
    return out, [k for k in keeps if k.line not in used
                 and (k.view == "*" or k.view in views)], retained


def write_kept_report(path: Path, retained: list[tuple[Site, Keep]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = ["\t".join(("file", "line", "owner", "scope", "spelling", "group", "detail",
                        "ledger_line", "deferred_identity", "reason"))]
    for site, keep in retained:
        lines.append("\t".join((site.file, str(site.line), site.function,
                                site.scope, site.spelling, site.review_group,
                                site.review_context, str(keep.line),
                                "yes" if "@identity-TODO" in keep.reason else "no",
                                keep.reason)))
    write_text(path, "\n".join(lines) + "\n")


def kept_summary(retained: list[tuple[Site, Keep]]) -> str:
    deferred = [site for site, keep in retained
                if "@identity-TODO" in keep.reason]
    deferred_scopes = Counter(site.scope for site in deferred)
    any_value = sum(keep.spelling == "*" for _, keep in retained)
    suggested = sum(site.proven for site, _keep in retained)
    return (f"{len(retained)} ledger-kept numeric site(s): "
            f"{len(deferred)} with deferred identity "
            f"({deferred_scopes['function-body']} function-body, "
            f"{deferred_scopes['data-initializer-or-extent']} data/extent), "
            f"{any_value} accepted by any-value rows, "
            f"{suggested} AST suggestions retained by a reason")


def write_open_report(path: Path, sites: list[Site]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = ["\t".join(("file", "line", "owner", "spelling", "group", "detail",
                        "replacement"))]
    for site in sites:
        lines.append("\t".join((site.file, str(site.line), site.function,
                                site.spelling, site.review_group,
                                site.review_context, site.replacement)))
    write_text(path, "\n".join(lines) + "\n")


def write_floor(path: Path, floor: int) -> None:
    text = path.read_text() if path.is_file() else ""
    lines = [line for line in text.splitlines() if not line.startswith("#floor")]
    head = [line for line in lines if line.startswith("#")]
    body = [line for line in lines if not line.startswith("#")]
    write_text(path, "\n".join(head + [f"#floor\t{floor}"] + body) + "\n")


def open_summary(sites: list[Site]) -> str:
    groups = Counter(site.review_group for site in sites)
    detail = ", ".join(f"{name} {count}" for name, count in groups.most_common())
    return f"{len(sites)} open (untracked) numeric spelling(s): {detail}"


def summary(sites: list[Site]) -> str:
    scopes = Counter(site.scope for site in sites)
    classes = Counter(site.classification for site in sites)
    values = Counter(site.value for site in sites
                     if site.scope == "function-body")
    nontrivial = [site for site in sites
                  if site.scope == "function-body" and site.value not in (-1, 0, 1)]
    nontrivial_groups = Counter(site.review_group for site in nontrivial)
    return (f"{len(sites)} bare numeric spelling(s): "
            f"{scopes['function-body']} function-body, "
            f"{scopes['data-initializer-or-extent']} data/extent, "
            f"{scopes['named-enum-definition']} named-enum, "
            f"{scopes['field-or-class-extent']} field/class; "
            f"function 0/1/-1={values[0]}/{values[1]}/{values[-1]}; "
            f"nontrivial review={len(nontrivial)} "
            f"(call {nontrivial_groups['call-argument']}, "
            f"bitwise {nontrivial_groups['bitwise-or-packing']}, "
            f"bound {nontrivial_groups['comparison-or-bound']}, "
            f"arithmetic {nontrivial_groups['arithmetic']}, "
            f"payload {nontrivial_groups['initializer-payload']}, "
            f"unresolved {nontrivial_groups['unresolved']}); "
            f"proven replacements={sum(site.proven for site in sites)} "
            f"(NULL {classes['null-pointer']}, bool {classes['boolean']}, "
            f"enum {classes['enum']})")


def macro_review_actions(args, sites: list[Site]) -> int:
    from giten.verify import macro_reviews
    try:
        if args.init_macro_ledger or args.extend_macro_ledger:
            added = macro_reviews.extend(sites, initialize=args.init_macro_ledger)
            print(f"[constants] appended {added} pending macro literal review(s)")
        if not args.macro_gate and not macro_reviews.LEDGER.exists():
            return 0
        findings, decisions = macro_reviews.audit(sites, report=not args.no_report)
    except (OSError, ValueError) as error:
        print(f"[constants] FATAL: {error}")
        return 2
    counts = Counter(row["decision"] for row in decisions.values())
    print("[constants] macro reviews: " + ", ".join(f"{name}={count}" for name, count in sorted(counts.items())))
    if args.macro_gate:
        for finding in findings[:20]:
            print(f"   {finding}")
        if findings:
            print(f"[constants] FAIL: {len(findings)} macro review finding(s)")
            return 1
        print("[constants] macro reviews OK")
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(prog="giten verify constants",
                                     description=__doc__)
    parser.add_argument("--gate", action="store_true",
                        help="fail on open-floor increases, untracked proven "
                             "sites, stale rows, or legacy boolean spellings")
    parser.add_argument("--view", choices=("retail", "fixed"), default="retail",
                        help="compilation view (fixed reports stay separate from the retail floor)")
    parser.add_argument("-v", "--verbose", action="store_true",
                        help="print every compiler-proven replacement")
    parser.add_argument("--fix", action="store_true",
                        help="apply untracked compiler-proven replacements")
    parser.add_argument("--no-report", action="store_true",
                        help="do not write derived numeric-literal reports")
    parser.add_argument("--list", metavar="FILTER", nargs="?", const="",
                        help="print the open constants whose file or owner "
                             "contains FILTER (all when empty)")
    parser.add_argument("--deferred-list", metavar="FILTER", nargs="?", const="",
                        help="print kept constants with @identity-TODO reasons "
                             "whose file or owner contains FILTER")
    parser.add_argument("--macro-list", metavar="FILTER", nargs="?", const="",
                        help="list numbers in macro replacement lists "
                             "without parsing translation units")
    parser.add_argument("--macro-gate", action="store_true",
                        help="check every written macro literal against its semantic review")
    macro_actions = parser.add_mutually_exclusive_group()
    macro_actions.add_argument("--init-macro-ledger", action="store_true",
                              help="initialize missing macro reviews with pending sites")
    macro_actions.add_argument("--extend-macro-ledger", action="store_true",
                              help="append newly written macro sites as pending")
    parser.add_argument("--update-floor", action="store_true",
                        help="lower the committed floor to the current open count")
    parser.add_argument("--jobs", type=int,
                        default=min(4, multiprocessing.cpu_count()),
                        help="parallel libclang workers (default: up to 4)")
    args = parser.parse_args(argv)
    suffix = "_fixed" if args.view == "fixed" else ""
    report_path = lambda path: path.with_name(path.stem + suffix + path.suffix)
    if args.macro_list is not None and args.gate:
        parser.error("--macro-list is a source-only query; omit --gate or use --macro-gate")
    macro_only = (args.macro_gate or args.init_macro_ledger or args.extend_macro_ledger) and not args.gate
    if args.macro_list is not None or macro_only:
        try:
            macro_sites = macro_body_literals()
        except RuntimeError as exc:
            print(f"[constants] FATAL: {exc}")
            return 2
        if not args.no_report:
            write_macro_report(MACRO_REPORT, macro_sites)
        for site in macro_sites if args.macro_list is not None else ():
            if not args.macro_list or args.macro_list in site.file \
                    or args.macro_list in site.function:
                print(f"{site.file}:{site.line}:{site.column}\t{site.function}\t"
                      f"{site.spelling}\t{site.context_type}")
        print(f"[constants] {macro_summary(macro_sites)}; "
              "separate from the AST constants floor")
        return macro_review_actions(args, macro_sites)
    try:
        sites, errors = scan(jobs=max(1, args.jobs), view=args.view)
    except (FileNotFoundError, RuntimeError) as exc:
        print(f"[constants] FATAL: {exc}")
        return 2
    if errors:
        for error in errors[:20]:
            print(f"   {error}")
        if len(errors) > 20:
            print(f"   ... and {len(errors) - 20} more")
        print(f"[constants] FATAL: {len(errors)} translation unit(s) did not parse")
        return 2
    if args.fix:
        keeps, _floor, _errors = load_worklist()
        remaining, _stale = open_sites(sites, keeps)
        try:
            applied = apply_proven(remaining, repo=REPO)
        except (OSError, RuntimeError) as exc:
            print(f"[constants] FATAL: {exc}")
            return 2
        print(f"[constants] applied {applied} compiler-proven replacement(s)")
        return 0
    keeps, floor, worklist_errors = load_worklist()
    if args.view == "fixed":
        # Fixed-only source is reviewed without changing the established
        # retail floor. Its explicit gate requires every site accounted for.
        floor = 0
    remaining, stale, retained = classify_sites(sites, keeps, view=args.view)
    try:
        macro_sites = macro_body_literals()
    except RuntimeError as exc:
        print(f"[constants] FATAL: {exc}")
        return 2
    if not args.no_report:
        write_report(report_path(REPORT), sites)
        write_open_report(report_path(OPEN_REPORT), remaining)
        write_kept_report(report_path(KEPT_REPORT), retained)
        write_macro_report(MACRO_REPORT, macro_sites)
        write_context_report(report_path(BUILD / "gen/constant_contexts.tsv"), sites)
        write_text(report_path(BUILD / "gen/constants_coverage.json"),
                   json.dumps(scan.last_inputs, indent=2) + "\n")
    macro_status = macro_review_actions(args, macro_sites)
    if args.list is not None:
        for site in remaining:
            if args.list in site.file or args.list in site.function:
                note = f" -> {site.replacement}" if site.replacement else ""
                print(f"{site.file}:{site.line}:{site.column}\t{site.function}\t"
                      f"{site.spelling}\t{site.review_group}\t"
                      f"{site.review_context}{note}")
    if args.deferred_list is not None:
        for site, keep in retained:
            if "@identity-TODO" not in keep.reason:
                continue
            if (args.deferred_list not in site.file
                    and args.deferred_list not in site.function):
                continue
            print(f"{site.file}:{site.line}:{site.column}\t{site.function}\t"
                  f"{site.spelling}\t{site.review_group}\t"
                  f"{site.review_context}\t{WORKLIST.name}:{keep.line}\t"
                  f"{keep.reason}")
    bad = findings(remaining)
    legacy_booleans = legacy_boolean_spellings(repo=REPO)
    if args.verbose:
        for finding in bad + legacy_booleans:
            print(f"   {finding}")
    print(f"[constants] {summary(sites)}")
    print(f"[constants] legacy TRUE/FALSE spelling(s): {len(legacy_booleans)}")
    print(f"[constants] {macro_summary(macro_sites)} "
          "(separate source-spelling worklist)")
    if not args.no_report:
        print(f"[constants] report: {report_path(REPORT).relative_to(REPO)}")
    for unit in RETAIL_VIEW_UNITS:
        print(f"   {unit}: read in the retail view; the strict-enum view does not parse")
    print(f"[constants] {open_summary(remaining)}; floor "
          f"{floor if floor is not None else 'unset'} "
          f"({WORKLIST.relative_to(REPO)}: {len(keeps)} kept row(s))")
    print(f"[constants] {kept_summary(retained)}; open floor excludes these sites")
    if not args.no_report:
        print(f"[constants] open list: {report_path(OPEN_REPORT).relative_to(REPO)}")
        print(f"[constants] kept list: {report_path(KEPT_REPORT).relative_to(REPO)}")
        print(f"[constants] macro list: {MACRO_REPORT.relative_to(REPO)}")
    for error in worklist_errors:
        print(f"   {error}")
    for keep in stale:
        print(f"   {WORKLIST.name}:{keep.line}: keeps no constant (stale row)")
    if args.update_floor:
        if args.view != "retail":
            print("[constants] FATAL: --update-floor applies only to the retail view")
            return 2
        if floor is None or len(remaining) < floor:
            write_floor(WORKLIST, len(remaining))
            print(f"[constants] floor -> {len(remaining)}")
        return 0
    failed = []
    if bad or legacy_booleans:
        failed.append(f"{len(bad)} compiler-proven replacement(s), "
                      f"{len(legacy_booleans)} legacy boolean spelling(s)")
    if floor is not None and len(remaining) > floor:
        failed.append(f"open constants rose {floor} -> {len(remaining)}")
    if stale or worklist_errors:
        failed.append(f"{len(stale)} stale and {len(worklist_errors)} malformed "
                      f"work-list row(s)")
    if args.gate and failed:
        print(f"[constants] FAIL: {'; '.join(failed)}")
        return 1
    if macro_status:
        return macro_status
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
