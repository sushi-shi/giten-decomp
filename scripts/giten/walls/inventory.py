"""List the functions below the requested score in the current report.

    giten walls inventory [--unit U] [--below PCT] [--todo]
                          [--json] [--limit N]

The model supplies addresses and sizes. The ledger records the best score
for the current source (MAX) and the all-time peak (HIST). A changed source
fingerprint resets MAX to the current result even before the next bank.
A lower result for unchanged source leaves MAX intact.

Rows are ordered by HIST. L marks a lost peak. Read `walls priors` before
recovering it, since an earlier implementation may have been incorrect.
R marks a current result below MAX. P marks a function previously matched
by the current source.

`--todo` skips EH funclets, functions with an exact MAX and terminal reviews
for the current source. A historic match alone leaves a changed body in the
queue. Open reviews and @early-stop comments do not exclude a function.
"""

from __future__ import annotations

import json

from giten.core.paths import BUILD
from giten.verify import baseline
from giten.verify.fingerprints import fingerprinter, real_edit
from giten.verify.scores import is_eh_band

REPORTS = (BUILD / "objdiff/compare-new/report.json",
           BUILD / "objdiff/report.json")


def report_scores() -> tuple[str, dict[tuple[str, str], float]]:
    """(report path used, {(unit, symbol): fuzzy%})."""
    for path in REPORTS:
        if path.is_file():
            doc = json.loads(path.read_text())
            out = {}
            for u in doc.get("units", []):
                uname = u["name"].split("/")[-1]
                for f in u.get("functions", []):
                    out[(uname, f["name"])] = float(
                        f.get("fuzzy_match_percent") or 0.0)
            return str(path), out
    raise SystemExit("[walls] no report.json - run `giten compare` first")


def baseline_rows() -> dict[int, tuple[float, float, str]]:
    """Index ledger MAX, HIST and source fingerprint by retail address."""
    return {f["addr"]: (f["best"], f["hist"], f["fp"])
            for f in baseline.load().values() if f["addr"] is not None}


def build(
    unit: str | None = None,
    below: float = 100.0,
    todo: bool = False,
) -> list[dict]:
    from giten.model import resolve
    from giten.walls.reviews import TERMINAL_STATUSES, current as current_reviews
    _path, scores = report_scores()
    best = baseline_rows()
    fingerprint, _, _ = fingerprinter()
    reviews = current_reviews() if todo else {}
    by_name: dict[tuple[str, str], object] = {}
    for b in resolve().functions:
        if b.name:
            by_name[(b.unit, b.name)] = b
    rows = []
    for (u, sym), pct in scores.items():
        if pct >= below or (unit and u != unit):
            continue
        b = by_name.get((u, sym))
        rva = b.rva if b else None
        bank, hist, src_hash = best.get(rva, (None, None, ""))
        if src_hash and real_edit(src_hash, fingerprint(u, sym)):
            bank = baseline.at_ledger_precision(pct)
        review = reviews.get(rva)
        if todo and (
            is_eh_band(sym)
            or bank == 100.0
            or (review is not None and review["status"] in TERMINAL_STATUSES)
        ):
            continue
        rows.append({
            "rva": f"0x{rva:06x}" if rva is not None else "",
            "unit": u, "symbol": sym, "cur": pct,
            "hist_max": hist, "size": f"0x{b.size:x}" if b else "",
            "bank": bank,
            "lost": (round(hist - bank, 4)
                     if bank is not None and hist is not None
                     and baseline.below_best(bank, hist) else 0.0),
            "regressed": bank is not None and baseline.below_best(pct, bank),
            "proven": bank == 100.0,
            "review_status": review["status"] if review else "",
            "review_class": review["wall_class"] if review else "",
            "review_evidence": review["evidence"] if review else "",
        })
    # ascending historical MAX, unknowns last, then ascending current
    rows.sort(key=lambda r: (r["hist_max"] is None,
                             r["hist_max"] if r["hist_max"] is not None else 0,
                             r["cur"]))
    return rows


def main(argv=None) -> int:
    import argparse
    ap = argparse.ArgumentParser(
        prog="giten walls inventory", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--unit", help="restrict to one unit of config/units.toml")
    ap.add_argument("--below", type=float, default=100.0,
                    help="score ceiling for a row to count as a wall")
    ap.add_argument("--limit", type=int, default=40, help="rows to print")
    ap.add_argument(
        "--todo",
        action="store_true",
        help="exclude EH funclets, exact MAX and current bounded or exact reviews",
    )
    ap.add_argument("--json", action="store_true", help="the rows as JSON")
    a = ap.parse_args(argv)
    from giten.walls import check_unit
    check_unit(a.unit)
    rows = build(a.unit, a.below, a.todo)
    excluded = build(a.unit, a.below, False) if a.todo else []
    if a.json:
        print(json.dumps(rows, indent=2))
        return 0
    n_reg = sum(r["regressed"] for r in rows)
    n_prov = sum(r["proven"] for r in rows)
    n_eh = sum(1 for r in rows if is_eh_band(r["symbol"]))
    lost = [r for r in rows if r["lost"]]
    queue = " todo" if a.todo else ""
    print(f"[walls] {len(rows)}{queue} function(s) below {a.below:g}%  "
          f"({n_prov} proven-at-100 dips, {n_reg} below their bank"
          + (f", {n_eh} EH-band funclets - scored, NOT reconstruction targets"
             if n_eh else "") + ")")
    if a.todo:
        shown = {r["rva"] for r in rows}
        gone = [r for r in excluded if r["rva"] not in shown
                and not is_eh_band(r["symbol"])]
        if gone:
            n_exact = sum(r["proven"] for r in gone)
            print(f"        Excluded {n_exact} exact for current source and "
                  f"{len(gone) - n_exact} with a terminal review.")
    if lost:
        print(f"        {len(lost)} lost peak(s) (L). Read `walls priors` before "
              "restoring an earlier implementation.")
    print(f"{'rva':>10}  {'hist':>6}  {'bank':>6}  {'cur':>6}  {'size':>7}  "
          f"unit/symbol")
    for r in rows[:a.limit]:
        hist = f"{r['hist_max']:6.2f}" if r["hist_max"] is not None else "     ?"
        bank = f"{r['bank']:6.2f}" if r["bank"] is not None else "     ?"
        flag = " L" if r["lost"] else (
            " R" if r["regressed"] else ("  " if not r["proven"] else " P"))
        review = ""
        if a.todo and r["review_status"]:
            review = f" [{r['review_status']}/{r['review_class']}]"
        print(f"{r['rva']:>10}  {hist}  {bank}  {r['cur']:6.2f}  "
              f"{r['size']:>7}{flag} {r['unit']}/{r['symbol'][:60]}{review}")
    if len(rows) > a.limit:
        print(f"  ... {len(rows) - a.limit} more (--limit)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
