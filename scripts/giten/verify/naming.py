"""Inventory source function/helper names and enforce semantic-review coverage.

Clang declaration identities join prototypes, definitions, and references.
Retail claims supply addresses, not original-name provenance. Human decisions
must state the contract and evidence; generated/library identities are listed
separately so an excluded target cannot disappear from the coverage view.
"""
from __future__ import annotations

import argparse
import csv
import ctypes
import hashlib
import io
import json
import re
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from giten.core import tsv, msvc_names
from giten.core.paths import BUILD, REPO
from giten.verify.constants import _flags, _source_path, _require_cl_mode
from giten.verify.macro_reviews import definition_digest
from giten.verify.srcscan import blank_comments

LEDGER = REPO / "config/reviews/naming.tsv"
FIELDS = ("identity", "owner", "rva", "kind", "name", "decision", "provenance",
          "contract", "evidence", "digest", "next_evidence")
FUNCTION_KINDS = frozenset(("FUNCTION_DECL", "CXX_METHOD", "CONSTRUCTOR", "DESTRUCTOR",
                            "CONVERSION_FUNCTION", "FUNCTION_TEMPLATE"))
DECISIONS = frozenset(("pending", "retain", "rename", "deferred"))
PROVENANCE = frozenset(("original", "external-api", "behavioral", "deferred"))
_FUNCTION_MACRO = re.compile(
    r"^[ \t]*#[ \t]*define[ \t]+(?P<name>[A-Za-z_]\w*)\("
    r"(?P<parameters>[^\n]*?\))(?P<body>(?:[^\n]*\\\n)*[^\n]*)", re.M)
SCAFFOLD_HEADERS = frozenset(("include/rva.h", "include/EnumDomain.h", "include/Enums.h"))


def qualified(node):
    names = [node.spelling]
    parent = node.semantic_parent
    while parent is not None and parent.kind.name in ("CLASS_DECL", "STRUCT_DECL", "UNION_DECL", "NAMESPACE"):
        if parent.spelling:
            names.append(parent.spelling)
        parent = parent.semantic_parent
    return "::".join(reversed(names))


def manglings(cidx, node):
    names = [node.mangled_name] if node.mangled_name else []
    if node.kind.name not in ("CONSTRUCTOR", "DESTRUCTOR"):
        return names

    class String(ctypes.Structure):
        _fields_ = [("data", ctypes.c_void_p), ("flags", ctypes.c_uint)]

    class StringSet(ctypes.Structure):
        _fields_ = [("strings", ctypes.POINTER(String)), ("count", ctypes.c_uint)]

    # Use plain structures: cindex._CXString owns individual results, while
    # this API owns the whole set. Individual destructors would double-free.
    query = ctypes.CFUNCTYPE(ctypes.POINTER(StringSet), cidx.Cursor)(
        ("clang_Cursor_getCXXManglings", cidx.conf.lib))
    read = ctypes.CFUNCTYPE(ctypes.c_char_p, String)(("clang_getCString", cidx.conf.lib))
    dispose = ctypes.CFUNCTYPE(None, ctypes.POINTER(StringSet))(("clang_disposeStringSet", cidx.conf.lib))
    result = query(node)
    if result:
        try:
            names.extend(read(result.contents.strings[index]).decode()
                         for index in range(result.contents.count))
        finally:
            dispose(result)
    return list(dict.fromkeys(names))


def _worker(payload):
    entry, view, repo_text = payload
    repo = Path(repo_text)
    import clang.cindex as cidx
    path = _source_path(entry, repo)
    args = _flags(entry)
    _require_cl_mode(args)
    if view == "fixed":
        args.append("/DGITEN_BUGFIX")
    try:
        tu = cidx.Index.create().parse(str(path), args=args)
    except cidx.TranslationUnitLoadError as error:
        return [], [], [f"{path} [{view}]: {error}"]
    errors = [str(diag) for diag in tu.diagnostics if diag.severity >= cidx.Diagnostic.Error]
    if errors:
        return [], [], [f"{path} [{view}]: {errors[0]}"]
    files, raw = {}, {}

    def location(node):
        if node.location.file is None:
            return None
        name = node.location.file.name
        if name not in files:
            try:
                file = Path(name).resolve().relative_to(repo)
                files[name] = str(file) if file.parts[0] in ("src", "include") else None
            except ValueError:
                files[name] = None
        return files[name]

    rows, references = [], []

    def walk(node, owner=""):
        file = location(node)
        if node.location.file is not None and file is None:
            return
        if file and node.kind.name in FUNCTION_KINDS:
            identity = node.get_usr()
            if not identity:
                identity = f"source:{file}:{qualified(node)}:{node.displayname}"
            owner = identity
            if file not in raw:
                raw[file] = (repo / file).read_bytes()
            source = raw[file][node.extent.start.offset:node.extent.end.offset].decode("utf-8")
            parameters = ";".join(f"{parameter.type.spelling} {parameter.spelling}".strip()
                                  for parameter in node.get_arguments())
            rows.append({"identity": identity, "owner": file, "name": qualified(node),
                         "kind": "function", "mangled": ";".join(
                             msvc_names.func(name, decorated=True) for name in manglings(cidx, node)), "view": view,
                         "definition": node.is_definition(), "line": node.location.line,
                         "signature": node.type.spelling, "parameters": parameters,
                         "body": definition_digest(source, node.type.get_canonical().spelling)})
        if file and node.kind == cidx.CursorKind.VAR_DECL and not owner:
            owner = node.get_usr() or f"source:{file}:{node.spelling}"
        if file and node.kind in (cidx.CursorKind.DECL_REF_EXPR, cidx.CursorKind.MEMBER_REF_EXPR,
                                  cidx.CursorKind.CALL_EXPR) and node.referenced is not None:
            referenced = node.referenced
            if referenced.kind.name in FUNCTION_KINDS and location(referenced):
                references.append({"identity": referenced.get_usr(), "owner": owner,
                                   "file": file, "line": node.location.line, "view": view})
        for child in node.get_children():
            walk(child, owner)

    walk(tu.cursor)
    return rows, references, []


def collect(*, jobs=2):
    cdb = BUILD / "clangd/compile_commands.json"
    entries = json.loads(cdb.read_text())
    expected = {path.resolve() for path in (REPO / "src").rglob("*")
                if path.is_file() and path.suffix in (".c", ".cpp")}
    actual = {_source_path(entry, REPO) for entry in entries}
    if actual != expected or len(entries) != len(actual):
        raise ValueError("naming requires complete, current C/C++ compilation coverage")
    snapshots = {path: hashlib.sha256(path.read_bytes()).hexdigest()
                 for root in (REPO / "src", REPO / "include") for path in root.rglob("*")
                 if path.is_file() and path.suffix in (".c", ".cpp", ".h", ".hpp", ".inl", ".inc", ".rc")}
    payloads = [(entry, view, str(REPO)) for view in ("retail", "fixed") for entry in entries]
    pool = ProcessPoolExecutor(max_workers=max(1, jobs)) if jobs > 1 else None
    results = pool.map(_worker, payloads) if pool else map(_worker, payloads)
    declarations, references, errors = defaultdict(list), defaultdict(list), []
    try:
        for rows, uses, failures in results:
            errors.extend(failures)
            for row in rows:
                declarations[row["identity"]].append(row)
            for use in uses:
                references[use["identity"]].append(use)
    finally:
        if pool:
            pool.shutdown()
    from giten.model import resolve
    model = resolve()
    errors.extend(str(error) for error in model.violations)
    by_name = defaultdict(list)
    claims = []
    for binding in model.functions:
        if binding.channel in ("src", "src_decl"):
            by_name[binding.name].append(binding)
        elif binding.channel:
            claims.append({"rva": f"0x{binding.rva:06x}", "name": binding.name,
                           "channel": binding.channel, "coverage": "generated/library"})
    inventory, admitted = [], set()
    for identity, declarations_of_name in sorted(declarations.items()):
        unique = {(row["owner"], row["line"], row["view"], row["body"]): row
                  for row in declarations_of_name}
        rows = list(unique.values())
        definitions = [row for row in rows if row["definition"]]
        primary = sorted(definitions or rows, key=lambda row: (row["owner"], row["line"]))[0]
        bindings = {binding.rva: binding for row in rows for name in row["mangled"].split(";")
                    for binding in by_name.get(name, ())}
        if len(bindings) > 1:
            errors.append(f"{primary['name']}: declaration identity maps to multiple retail bodies")
        for binding in bindings.values():
            admitted.add(binding.rva)
            claims.append({"rva": f"0x{binding.rva:06x}", "name": binding.name,
                           "channel": binding.channel, "coverage": identity})
        digest = hashlib.sha256(json.dumps(sorted((row["owner"], row["view"], row["body"])
                                                   for row in rows), sort_keys=True).encode()).hexdigest()
        inventory.append({"identity": identity, "owner": primary["owner"], "name": primary["name"],
                          "kind": "function", "rva": ";".join(f"0x{rva:06x}" for rva in sorted(bindings)),
                          "digest": digest, "views": ";".join(sorted({row["view"] for row in rows})),
                          "definition": "yes" if definitions else "no", "signature": primary["signature"],
                          "parameters": primary["parameters"],
                          "declarations": ";".join(sorted({f"{row['owner']}:{row['line']}" for row in rows})),
                          "references": ";".join(sorted({f"{use['file']}:{use['line']}" for use in references[identity]}))})
    for bindings in by_name.values():
        for binding in bindings:
            if binding.rva not in admitted:
                errors.append(f"{binding.name} at 0x{binding.rva:06x}: claimed source body absent from naming inventory")
    for path in snapshots:
        relative = str(path.relative_to(REPO))
        if relative in SCAFFOLD_HEADERS:
            continue
        text = blank_comments(path.read_bytes().decode("latin1"))
        seen = defaultdict(int)
        for match in _FUNCTION_MACRO.finditer(text):
            name = match.group("name")
            seen[name] += 1
            suffix = f":definition:{seen[name]}" if seen[name] > 1 else ""
            identity = f"macro:{relative}:{name}{suffix}"
            digest = definition_digest(match.group(), "")
            inventory.append({"identity": identity, "owner": relative, "name": name, "kind": "macro",
                              "rva": "", "digest": digest, "views": "written", "definition": "yes",
                              "signature": match.group("parameters"), "parameters": "",
                              "declarations": f"{relative}:{text.count(chr(10), 0, match.start()) + 1}",
                              "references": ""})
    if any(not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != digest
           for path, digest in snapshots.items()):
        errors.append("source changed during naming census")
    return inventory, claims, errors


def extend(inventory, *, initialize=False):
    if initialize:
        if LEDGER.exists():
            raise ValueError("naming ledger already exists")
        banner, rows = [], []
    else:
        banner, header, rows = tsv.read(LEDGER)
        if tuple(header) != FIELDS:
            raise ValueError("unexpected naming ledger schema")
    existing = {row["identity"] for row in rows}
    added = 0
    for entity in inventory:
        if entity["identity"] in existing:
            continue
        row = {field: "" for field in FIELDS}
        row.update({field: entity[field] for field in ("identity", "owner", "rva", "kind", "name", "digest")})
        row["decision"] = "pending"
        rows.append(row)
        existing.add(entity["identity"])
        added += 1
    tsv.write(LEDGER, banner, list(FIELDS), rows)
    return added


def audit(inventory):
    if not LEDGER.exists():
        return ["missing naming ledger; run --init-ledger"]
    _banner, header, rows = tsv.read(LEDGER)
    if tuple(header) != FIELDS:
        return ["unexpected naming ledger schema"]
    current = {row["identity"]: row for row in inventory}
    findings, seen = [], set()
    for row in rows:
        identity = row["identity"]
        if identity in seen:
            findings.append(f"{identity}: duplicate naming review")
        seen.add(identity)
        entity = current.get(identity)
        if entity is None:
            findings.append(f"{identity}: stale naming review")
            continue
        if row["decision"] not in DECISIONS:
            findings.append(f"{identity}: invalid naming decision")
        elif row["decision"] == "pending":
            findings.append(f"{row['name']}: naming review pending")
            continue
        for field in ("owner", "rva", "kind", "name", "digest"):
            if row[field] != entity[field]:
                findings.append(f"{identity}: reviewed {field} changed")
        if row["provenance"] not in PROVENANCE or not row["contract"] or not row["evidence"]:
            findings.append(f"{identity}: reviewed name needs provenance, contract, and evidence")
        if row["decision"] == "deferred" and not row["next_evidence"]:
            findings.append(f"{identity}: deferred identity needs its next evidence")
    findings.extend(f"{identity}: missing naming review" for identity in sorted(set(current) - seen))
    return findings


def main(argv=None):
    parser = argparse.ArgumentParser(prog="giten verify naming", description=__doc__)
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument("--init-ledger", action="store_true")
    actions.add_argument("--extend-ledger", action="store_true")
    parser.add_argument("--jobs", type=int, default=2)
    args = parser.parse_args(argv)
    try:
        inventory, claims, errors = collect(jobs=args.jobs)
        for name, rows in (("naming_inventory", inventory), ("naming_claims", claims)):
            stream = io.StringIO()
            writer = csv.DictWriter(stream, fieldnames=list(rows[0]) if rows else ["identity"], delimiter="\t", lineterminator="\n")
            writer.writeheader(); writer.writerows(rows)
            tsv.write_text(BUILD / f"gen/{name}.tsv", stream.getvalue())
        if errors:
            raise ValueError("; ".join(errors[:12]))
        if args.init_ledger or args.extend_ledger:
            print(f"[naming] appended {extend(inventory, initialize=args.init_ledger)} pending review(s)")
        findings = audit(inventory)
    except (OSError, ValueError, KeyError) as error:
        print(f"[naming] FATAL: {error}")
        return 2
    for finding in findings[:20]:
        print(f"   {finding}")
    print(f"[naming] {len(inventory)} declaration/helper identities; {len(findings)} review finding(s)")
    return 1 if findings else 0


if __name__ == "__main__":
    raise SystemExit(main())
