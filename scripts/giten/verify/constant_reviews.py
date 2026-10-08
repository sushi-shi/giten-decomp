"""Per-file review coverage for retail/fixed constants and macro bodies.

The checklist records human evidence decisions. A clean literal floor alone
cannot mark a file reviewed. Reports must describe the current source and
compile database; completed rows also bind the file's local header closure.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
from collections import defaultdict
from pathlib import Path

from giten.core import tsv
from giten.core.paths import BUILD, REPO

LEDGER = REPO / "config/reviews/constants.tsv"
FIELDS = ("path", "status", "digest", "views", "evidence", "next_evidence")
STATUSES = frozenset(("pending", "reviewed", "reviewed-deferred", "third-party"))


def _rows(path: Path):
    if not path.is_file():
        raise ValueError(f"missing report: {path}; run the constants audit in retail and fixed views")
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def collect():
    from giten.verify.constants import macro_body_literals
    from giten.verify import macro_reviews
    coverage, sites, errors = {}, [], []
    cdb = BUILD / "clangd/compile_commands.json"
    cdb_digest = hashlib.sha256(cdb.read_bytes()).hexdigest()
    sources = {}
    for view in ("retail", "fixed"):
        suffix = "_fixed" if view == "fixed" else ""
        manifest_path = BUILD / f"gen/constants_coverage{suffix}.json"
        if not manifest_path.is_file():
            raise ValueError(f"{manifest_path}: missing coverage; run `giten verify constants --view {view}`")
        manifest = json.loads(manifest_path.read_text())
        if manifest["view"] != view or manifest["compile_database"] != cdb_digest:
            errors.append(f"{manifest_path}: stale compilation view or database")
        for file, digest in manifest["sources"].items():
            path = REPO / file
            if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
                errors.append(f"{file}: source changed since {view} constants census")
            sources[file] = digest
        for unit in manifest["coverage"]:
            if unit["view"] != view:
                errors.append(f"{unit['unit']}: incorrect coverage view")
        coverage[view] = manifest["coverage"]
        for row in _rows(BUILD / f"gen/bare_constants{suffix}.tsv"):
            row["view"] = view
            sites.append(row)
    current = {str(path.relative_to(REPO)) for root in (REPO / "src", REPO / "include")
               for path in root.rglob("*") if path.is_file()
               and path.suffix in (".c", ".cpp", ".h", ".hpp", ".inl", ".inc", ".rc")}
    if current != set(sources):
        errors.append("source file set differs from constants coverage")
    macros = macro_body_literals()
    macro_findings, decisions = macro_reviews.audit(macros)
    files = {}
    for file in sorted(current):
        headers = {file}
        views = set()
        for view, units in coverage.items():
            for unit in units:
                if file in unit["files"]:
                    views.add(view)
                    headers.update(header for header in unit["files"] if header.startswith("include/"))
        if file.endswith(".rc"):
            # Resource compilation is checked by the standalone export and
            # resource-tree gate; its IDs are read from the shared header.
            views.update(("retail", "fixed"))
            headers.update(("include/Win32.h", "include/Giten/Resource.h"))
        payload = {"sources": {name: sources[name] for name in sorted(headers)},
                   "views": sorted(views), "compile_database": cdb_digest}
        digest = hashlib.sha256(json.dumps(payload, sort_keys=True).encode()).hexdigest()
        files[file] = {"digest": digest, "views": ";".join(sorted(views))}
    return files, sites, macros, decisions, errors, macro_findings


def extend(files, *, initialize=False):
    if initialize:
        if LEDGER.exists():
            raise ValueError(f"{LEDGER}: checklist already exists")
        banner, rows = [], []
    else:
        banner, header, rows = tsv.read(LEDGER)
        if tuple(header) != FIELDS:
            raise ValueError(f"{LEDGER}: unexpected constants review schema")
    existing = {row["path"] for row in rows}
    for file, inputs in files.items():
        if file not in existing:
            rows.append({"path": file, "status": "pending", "digest": inputs["digest"],
                         "views": inputs["views"], "evidence": "", "next_evidence": ""})
    tsv.write(LEDGER, banner, list(FIELDS), rows)
    return len(set(files) - existing)


def audit(files, sites, macros, decisions):
    from giten.verify.constants import Site, load_worklist, classify_sites
    from giten.verify import macro_reviews
    _banner, header, rows = tsv.read(LEDGER)
    if tuple(header) != FIELDS:
        return [f"{LEDGER}: unexpected constants review schema"]
    literals = [Site(**{**row, "line": int(row["line"]), "column": int(row["column"]),
                        "offset": int(row["offset"]), "value": int(row["value"]) if row["value"] else None,
                        "macro_occurrence": int(row.get("macro_occurrence") or 0)}) for row in sites]
    keeps, _floor, keep_errors = load_worklist()
    opened, _stale, retained = classify_sites(literals, keeps)
    open_files = {site.file for site in opened}
    deferred = defaultdict(list)
    for site, keep in retained:
        if "@identity-TODO" in keep.reason:
            deferred[site.file].append(keep.reason)
    macro_open = set()
    for site in macros:
        row = decisions.get(macro_reviews.key(site))
        if row is None or row["decision"] == "pending":
            macro_open.add(site.file)
        elif row["decision"] == "deferred":
            deferred[site.file].append(row["next_evidence"])
    findings = list(keep_errors)
    seen = set()
    for row in rows:
        file = row["path"]
        if file in seen:
            findings.append(f"{file}: duplicate file review")
        seen.add(file)
        if file not in files:
            findings.append(f"{file}: stale file review")
            continue
        status = row["status"]
        if status not in STATUSES:
            findings.append(f"{file}: invalid review status")
        elif status == "pending":
            findings.append(f"{file}: constants review pending")
            continue
        if row["digest"] != files[file]["digest"] or row["views"] != files[file]["views"]:
            findings.append(f"{file}: source, headers, or view coverage changed since review")
        if files[file]["views"] != "fixed;retail":
            findings.append(f"{file}: incomplete view coverage")
        if not row["evidence"].strip():
            findings.append(f"{file}: completed review needs evidence")
        if status == "third-party":
            if not row["next_evidence"].strip():
                findings.append(f"{file}: third-party exception needs provenance and retained-spelling scope")
            continue
        if file in open_files or file in macro_open:
            findings.append(f"{file}: completed review still has open literals")
        if deferred[file] and status != "reviewed-deferred":
            findings.append(f"{file}: deferred identities require reviewed-deferred status")
        if status == "reviewed-deferred" and not row["next_evidence"].strip():
            findings.append(f"{file}: deferred file review needs its next evidence")
    for file in sorted(set(files) - seen):
        findings.append(f"{file}: missing file review")
    return findings


def main(argv=None):
    parser = argparse.ArgumentParser(prog="giten verify constant-reviews", description=__doc__)
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument("--init-ledger", action="store_true")
    actions.add_argument("--extend-ledger", action="store_true")
    args = parser.parse_args(argv)
    try:
        files, sites, macros, decisions, errors, macro_findings = collect()
        if errors:
            raise ValueError("; ".join(errors[:10]))
        if args.init_ledger or args.extend_ledger:
            added = extend(files, initialize=args.init_ledger)
            print(f"[constant-reviews] appended {added} pending file review(s)")
        findings = audit(files, sites, macros, decisions)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"[constant-reviews] FATAL: {error}")
        return 2
    for finding in findings[:20]:
        print(f"   {finding}")
    print(f"[constant-reviews] {len(files)} file(s), {len(findings)} review finding(s), "
          f"{len(macro_findings)} macro finding(s)")
    return 1 if findings or macro_findings else 0


if __name__ == "__main__":
    raise SystemExit(main())
