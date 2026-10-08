"""Review written macro literals, including inactive and unexpanded bodies."""
from __future__ import annotations

import hashlib
import re
from pathlib import Path

from giten.core import tsv
from giten.core.paths import BUILD, REPO
from giten.verify.srcscan import blank_comments

LEDGER = REPO / "config/reviews/macro-literals.tsv"
FIELDS = ("file", "macro", "definition", "condition", "occurrence", "spelling",
          "decision", "replacement", "reason", "next_evidence")
DECISIONS = frozenset(("pending", "name", "keep-structural", "keep-formula", "deferred"))
_TOKEN = re.compile(
    r'''"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[A-Za-z_]\w*|(?:\d[\w.]*|\.\d[\w.]*)'''
    r"|>>=|<<=|\.\.\.|##|->|\+\+|--|&&|\|\||<<|>>|<=|>=|==|!=|\+=|-=|\*=|/=|%=|&=|\|=|\^=|[^\s]")


def definition_digest(text: str, condition: str) -> str:
    """Ignore comments/formatting, preserving preprocessing tokens and strings."""
    code = blank_comments(text.replace("\\\n", ""))
    tokens = _TOKEN.findall(code)
    return hashlib.sha256((condition + "\0" + "\0".join(tokens)).encode("utf-8")).hexdigest()


def key(site) -> tuple[str, str, str, str]:
    return site.file, site.function, site.macro_definition, str(site.macro_occurrence)


def extend(sites, *, path: Path = LEDGER, initialize: bool = False) -> int:
    if initialize:
        if path.exists():
            raise ValueError(f"{path}: macro review ledger already exists")
        banner, rows = [], []
    else:
        banner, header, rows = tsv.read(path)
        if tuple(header) != FIELDS:
            raise ValueError(f"{path}: unexpected macro review schema")
    existing = {(row["file"], row["macro"], row["definition"], row["occurrence"]) for row in rows}
    added = 0
    for site in sites:
        if key(site) in existing:
            continue
        rows.append(dict(zip(FIELDS, (site.file, site.function, site.macro_definition,
                                     site.macro_condition, str(site.macro_occurrence), site.spelling,
                                     "pending", "", "", ""))))
        existing.add(key(site))
        added += 1
    tsv.write(path, banner, list(FIELDS), rows)
    return added


def audit(sites, *, path: Path = LEDGER, report: bool = True):
    findings, dispositions = [], {}
    if not path.is_file():
        return [f"{path}: missing macro review ledger; use --init-macro-ledger"], dispositions
    _banner, header, rows = tsv.read(path)
    if tuple(header) != FIELDS:
        return [f"{path}: unexpected macro review schema"], dispositions
    current = {key(site): site for site in sites}
    for number, row in enumerate(rows, 2):
        identity = row["file"], row["macro"], row["definition"], row["occurrence"]
        if identity in dispositions:
            findings.append(f"{path}:{number}: duplicate macro site")
            continue
        dispositions[identity] = row
        site = current.get(identity)
        if site is None:
            findings.append(f"{path}:{number}: stale macro definition or occurrence")
            continue
        if row["spelling"] != site.spelling or row["condition"] != site.macro_condition:
            findings.append(f"{path}:{number}: reviewed spelling or conditional context differs")
        decision = row["decision"]
        if decision not in DECISIONS:
            findings.append(f"{path}:{number}: invalid decision {decision!r}")
        elif decision == "pending":
            findings.append(f"{site.file}:{site.line}: {site.function} literal {site.spelling} is pending")
        elif not row["reason"].strip():
            findings.append(f"{path}:{number}: reviewed macro site needs a reason")
        elif decision == "deferred" and not row["next_evidence"].strip():
            findings.append(f"{path}:{number}: deferred macro site needs its next evidence")
        elif decision == "name":
            # A named object's defining value remains numeric. A proposal to
            # substitute another name remains open until source changes and
            # its obsolete literal row is removed.
            if site.context_type != "object-like" or row["replacement"] != site.function:
                findings.append(f"{path}:{number}: named replacement has not been applied")
        if decision in ("keep-structural", "keep-formula", "deferred") and row["replacement"]:
            findings.append(f"{path}:{number}: a kept literal cannot also request a replacement")
    for identity, site in current.items():
        if identity not in dispositions:
            findings.append(f"{site.file}:{site.line}: unreviewed macro literal {site.function} {site.spelling}")
    if report:
        output = []
        for identity, site in current.items():
            row = dispositions.get(identity)
            output.append([site.file, str(site.line), site.function, site.macro_definition,
                           str(site.macro_occurrence), site.spelling,
                           row["decision"] if row else "unreviewed",
                           row["reason"] if row else "", row["next_evidence"] if row else ""])
        tsv.write(BUILD / "gen/macro_literal_reviews.tsv", [],
                  ["file", "line", "macro", "definition", "occurrence", "spelling",
                   "decision", "reason", "next_evidence"], output)
    return findings, dispositions
