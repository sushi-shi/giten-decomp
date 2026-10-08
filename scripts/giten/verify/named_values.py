"""Evaluate named integer values and their destinations in the target ABI.

Macro probes exist only in libclang's unsaved source buffers. ``__typeof__``
keeps the expression's actual target type in both C and C++, unlike a probe
that first converts every value to a signed host-sized enum. The original
parse supplies definitions and uses; the probe parse supplies macro values.
"""
from __future__ import annotations

import ctypes
import hashlib
import re
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, replace
from pathlib import Path

from giten.verify.constants import _flags, _source_path, _require_cl_mode
from giten.verify.constant_context import semantic_context
from giten.verify.srcscan import blank_comments

_DEFINE = re.compile(
    r"^[ \t]*#[ \t]*define[ \t]+(?P<name>[A-Za-z_]\w*)"
    r"(?P<function>\([^\n]*?\))?(?P<body>(?:[^\n]*\\\n)*[^\n]*)", re.M)
_NUMBER = re.compile(r"(?<![\w.])(?:0[xX][0-9A-Fa-f]+|\d+)(?:[uUlL]*)(?![\w.])")
_INTEGER = frozenset(("BOOL", "CHAR_U", "UCHAR", "USHORT", "UINT", "ULONG",
                      "ULONGLONG", "CHAR_S", "SCHAR", "WCHAR", "SHORT", "INT",
                      "LONG", "LONGLONG", "ENUM"))
_UNSIGNED = frozenset(("BOOL", "CHAR_U", "UCHAR", "USHORT", "UINT", "ULONG", "ULONGLONG"))
_PROBE = "__giten_named_value_probe_"


@dataclass(frozen=True)
class Macro:
    name: str
    file: str
    line: int
    column: int
    offset: int
    body: str
    numeric: bool


@dataclass(frozen=True)
class Value:
    category: str
    value: int
    name: str
    file: str
    line: int
    column: int
    offset: int
    parent_name: str
    parent_file: str
    parent_offset: int
    domain: str
    expression: str
    type: str
    width: int
    signed: bool
    unit: str
    view: str
    uses: tuple[str, ...] = ()


@dataclass(frozen=True)
class MacroCoverage:
    file: str
    offset: int
    name: str
    unit: str
    view: str
    status: str
    detail: str


def inventory(repo: Path) -> list[Macro]:
    macros = []
    for root in (repo / "src", repo / "include"):
        for path in sorted(root.rglob("*")):
            if not path.is_file() or path.suffix not in (".c", ".cpp", ".h", ".hpp", ".inl", ".rc"):
                continue
            # Latin-1 maps one character to one source byte; retained offsets
            # therefore agree with Clang's locations even beside UTF-8 text.
            text = blank_comments(path.read_bytes().decode("latin1"))
            for match in _DEFINE.finditer(text):
                if match.group("function"):
                    continue
                body = " ".join(match.group("body").replace("\\\n", " ").split())
                if not body:
                    continue
                offset = match.start("name")
                line = text.count("\n", 0, offset) + 1
                column = offset - text.rfind("\n", 0, offset)
                macros.append(Macro(match.group("name"), str(path.relative_to(repo)),
                                    line, column, offset, body, bool(_NUMBER.search(body))))
    return macros


def integer_evaluator(cidx):
    """Bind the C evaluation API; unsigned results must not wrap through i64."""
    lib = cidx.conf.lib
    if not getattr(lib, "_giten_integer_evaluate", False):
        lib.clang_Cursor_Evaluate.argtypes = [cidx.Cursor]
        lib.clang_Cursor_Evaluate.restype = ctypes.c_void_p
        for name, result in (("getKind", ctypes.c_int), ("isUnsignedInt", ctypes.c_uint),
                             ("getAsUnsigned", ctypes.c_ulonglong),
                             ("getAsLongLong", ctypes.c_longlong)):
            function = getattr(lib, "clang_EvalResult_" + name)
            function.argtypes = [ctypes.c_void_p]
            function.restype = result
        lib.clang_EvalResult_dispose.argtypes = [ctypes.c_void_p]
        lib.clang_EvalResult_dispose.restype = None
        lib._giten_integer_evaluate = True

    def evaluate(cursor):
        result = lib.clang_Cursor_Evaluate(cursor)
        if not result:
            return None
        try:
            if lib.clang_EvalResult_getKind(result) != 1:
                return None
            if lib.clang_EvalResult_isUnsignedInt(result):
                return int(lib.clang_EvalResult_getAsUnsigned(result))
            return int(lib.clang_EvalResult_getAsLongLong(result))
        finally:
            lib.clang_EvalResult_dispose(result)
    return evaluate


def _type(node):
    ty = node.type.get_canonical()
    spelling = ty.spelling
    if ty.kind.name == "ENUM":
        ty = ty.get_declaration().enum_type.get_canonical()
    return spelling, ty.get_size() * 8, ty.kind.name not in _UNSIGNED


def _scope(node):
    parent = node.semantic_parent
    parts = []
    while parent is not None and parent.kind.name != "TRANSLATION_UNIT":
        if parent.spelling:
            parts.append(parent.spelling)
        parent = parent.semantic_parent
    return "::".join(reversed(parts)) + ("::<const>" if parts else "<const>")


def _worker(payload):
    entry, repo_text, view, macros = payload
    repo = Path(repo_text)
    import clang.cindex as cidx
    path = _source_path(entry, repo)
    unit = str(path.relative_to(repo))
    args = _flags(entry)
    _require_cl_mode(args)
    if view == "fixed":
        args.append("/DGITEN_BUGFIX")
    options = cidx.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD
    original = path.read_bytes()
    try:
        tu = cidx.Index.create().parse(str(path), args=args, options=options)
    except cidx.TranslationUnitLoadError as error:
        return [], [], [f"{unit} [{view}]: {error}"]
    errors = [str(diag) for diag in tu.diagnostics if diag.severity >= cidx.Diagnostic.Error]
    if errors:
        return [], [], [f"{unit} [{view}]: {errors[0]}"]
    evaluate = integer_evaluator(cidx)
    relative = {}

    def location(node):
        if node.location.file is None:
            return None
        name = node.location.file.name
        if name not in relative:
            try:
                candidate = Path(name).resolve().relative_to(repo)
                relative[name] = str(candidate) if candidate.parts[0] in ("src", "include") else None
            except ValueError:
                relative[name] = None
        return (relative[name], node.location.offset) if relative[name] else None

    macro_by_site = {(macro.file, macro.offset): macro for macro in macros}
    definitions = {}
    latest = {}
    expansions = {}
    for node in tu.cursor.get_children():
        where = location(node)
        if node.kind == cidx.CursorKind.MACRO_DEFINITION:
            latest[node.spelling] = where
            if where in macro_by_site:
                definitions[where] = macro_by_site[where]
        elif node.kind == cidx.CursorKind.MACRO_INSTANTIATION and where:
            referenced = node.referenced
            definition = location(referenced) if referenced is not None else None
            if definition in macro_by_site:
                expansions[where] = (definition, node.extent.end.offset)

    values = []
    uses = defaultdict(set)
    consumed = set()

    def add(category, node, where, value, domain="", expression=""):
        parent = node.semantic_parent
        parent_where = location(parent) if parent is not None else None
        spelling, width, signed = _type(node)
        values.append(Value(category, value, node.spelling, where[0], node.location.line,
                            node.location.column, where[1], parent.spelling if parent else "",
                            parent_where[0] if parent_where else "", parent_where[1] if parent_where else -1,
                            domain, expression, spelling, width, signed, unit, view))

    def walk(node, stack):
        where = location(node)
        if node.kind == cidx.CursorKind.ENUM_CONSTANT_DECL and where:
            add("enum", node, where, node.enum_value)
        elif node.kind == cidx.CursorKind.VAR_DECL and where:
            ty = node.type.get_canonical()
            if ty.kind.name in _INTEGER and ty.is_const_qualified():
                value = evaluate(node)
                if value is not None:
                    add("const", node, where, value, _scope(node))
        elif node.kind == cidx.CursorKind.DECL_REF_EXPR and where:
            referenced = node.referenced
            definition = location(referenced) if referenced is not None else None
            if definition:
                key, _label = semantic_context(cidx, node, stack)
                if key:
                    uses[definition].add(key)
        if where in expansions and node.kind.is_expression() and where not in consumed:
            definition, end = expansions[where]
            if node.extent.end.offset == end:
                consumed.add(where)
                key, _label = semantic_context(cidx, node, stack)
                if key:
                    uses[definition].add(key)
        if node.kind in (cidx.CursorKind.MACRO_DEFINITION, cidx.CursorKind.MACRO_INSTANTIATION,
                         cidx.CursorKind.INCLUSION_DIRECTIVE):
            return
        for child in node.get_children():
            walk(child, (*stack, node))

    for node in tu.cursor.get_children():
        # SDK declarations are not project values; avoid recursively walking
        # their large record and template forests for every unit.
        if node.location.file is not None and location(node) is None:
            continue
        walk(node, (tu.cursor,))

    probes = []
    probe_sites = {}
    coverage = []
    start_line = original.count(b"\n") + 2
    for where, macro in sorted(definitions.items()):
        if re.search(r"\b__(?:LINE|COUNTER|FILE)__\b", macro.body):
            coverage.append(MacroCoverage(*where, macro.name, unit, view,
                                          "context-dependent", "compiler source-location macro"))
            continue
        if any(token in macro.body for token in ('"', "{", "}", ";", "#")):
            coverage.append(MacroCoverage(*where, macro.name, unit, view,
                                          "non-expression", "replacement is not a scalar expression"))
            continue
        # A body probe is used only for a definition actually read in this
        # view. Name probes additionally check the final active definition.
        expressions = [("body", macro.body)]
        if latest[macro.name] == where:
            expressions.insert(0, ("name", macro.name))
        for kind, expression in expressions:
            index = len(probes)
            guard = f"#ifdef {macro.name}\n" if kind == "name" else ""
            text = f"{guard}static const __typeof__(({expression})) {_PROBE}{index} = ({expression});\n"
            if guard:
                text += "#endif\n"
            probes.append(text)
            probe_sites[_PROBE + str(index)] = (where, kind)
    contents = original.decode("utf-8") + "\n" + "".join(probes)
    try:
        probe_tu = cidx.Index.create().parse(str(path), args=args,
                                            unsaved_files=[(str(path), contents)], options=options)
    except cidx.TranslationUnitLoadError as error:
        return [], coverage, [f"{unit} [{view}] macro probes: {error}"]
    probe_diagnostics = []
    for diagnostic in probe_tu.diagnostics:
        if diagnostic.severity < cidx.Diagnostic.Warning:
            continue
        if diagnostic.location.file and Path(diagnostic.location.file.name).resolve() == path \
                and diagnostic.location.line >= start_line:
            probe_diagnostics.append(diagnostic)
        elif diagnostic.severity >= cidx.Diagnostic.Error:
            errors.append(f"{unit} [{view}] probe changed original parse: {diagnostic}")
    found = set()
    probe_results = defaultdict(dict)
    for node in probe_tu.cursor.get_children():
        if node.kind != cidx.CursorKind.VAR_DECL or node.spelling not in probe_sites:
            continue
        where, kind = probe_sites[node.spelling]
        macro = definitions[where]
        found.add(where)
        diagnostics = [diag.spelling for diag in probe_diagnostics
                       if node.extent.start.line <= diag.location.line <= node.extent.end.line]
        ty = node.type.get_canonical()
        value = evaluate(node) if ty.kind.name in _INTEGER else None
        status = "integer" if value is not None else "non-integer" if ty.kind.name not in _INTEGER else "nonconstant"
        if diagnostics:
            status = "unresolved"
        probe_results[where][kind] = (node, value, diagnostics, status, ty.spelling)
    for where, results in probe_results.items():
        # If the name survives, its current definition is authoritative. A
        # body result is the fallback for an actually observed #undef/copy.
        node, value, diagnostics, status, type_name = results.get("name", results.get("body"))
        macro = definitions[where]
        detail = "; ".join(diagnostics) or type_name
        if "name" not in results:
            detail += "; evaluated the active definition body after undef/redefinition"
        coverage.append(MacroCoverage(*where, macro.name, unit, view, status, detail))
        if value is not None and not diagnostics:
            spelling, width, signed = _type(node)
            values.append(Value("macro", value, macro.name, macro.file, macro.line, macro.column,
                                macro.offset, "", "", -1, "<macros>", macro.body,
                                spelling.removeprefix("const "), width, signed, unit, view))
    for where, macro in definitions.items():
        if where in found or any(row.file == where[0] and row.offset == where[1] for row in coverage):
            continue
        coverage.append(MacroCoverage(*where, macro.name, unit, view, "undefined-at-end",
                                      "name was undefined before the probe; inspect its expansion contexts"))
    values = [replace(value, uses=tuple(sorted(uses[(value.file, value.offset)]))) for value in values]
    if path.read_bytes() != original:
        errors.append(f"{unit}: source changed during named-value scan")
    return values, coverage, errors


def collect(entries: list[dict], repo: Path, *, jobs: int = 1, views=("retail", "fixed")):
    repo = repo.resolve()
    snapshots = {path: hashlib.sha256(path.read_bytes()).digest()
                 for root in (repo / "src", repo / "include") for path in root.rglob("*")
                 if path.is_file() and path.suffix in (".c", ".cpp", ".h", ".hpp", ".inl", ".rc")}
    macros = inventory(repo)
    payloads = [(entry, str(repo), view, macros) for view in views for entry in entries]
    pool = ProcessPoolExecutor(max_workers=jobs) if jobs > 1 else None
    results = pool.map(_worker, payloads) if pool else map(_worker, payloads)
    values, coverage, errors = [], [], []
    try:
        for rows, checked, failures in results:
            values.extend(rows)
            coverage.extend(checked)
            errors.extend(failures)
    finally:
        if pool:
            pool.shutdown()
    for path, digest in snapshots.items():
        if not path.is_file() or hashlib.sha256(path.read_bytes()).digest() != digest:
            errors.append(f"{path.relative_to(repo)}: changed during named-value scan")
    current = {path for root in (repo / "src", repo / "include") for path in root.rglob("*")
               if path.is_file() and path.suffix in (".c", ".cpp", ".h", ".hpp", ".inl", ".rc")}
    if current != set(snapshots):
        errors.append("source file set changed during named-value scan")
    seen = {(row.file, row.offset) for row in coverage}
    for macro in macros:
        if (macro.file, macro.offset) not in seen:
            coverage.append(MacroCoverage(macro.file, macro.offset, macro.name, "", "",
                                          "unreached", "no configured unit view reads this definition"))
    return values, macros, coverage, errors
