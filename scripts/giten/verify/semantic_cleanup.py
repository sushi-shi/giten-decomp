"""Run the explicit whole-source semantic cleanup audits.

Normal build tiers remain the retail/model verification path. This command
refreshes both literal views, all named values, and naming coverage before
checking their human review ledgers. One incomplete review does not prevent
the independent inventories from being refreshed.
"""
from __future__ import annotations

import argparse


def main(argv=None):
    parser = argparse.ArgumentParser(prog="giten verify semantic-cleanup", description=__doc__)
    parser.add_argument("--jobs", type=int, default=2)
    args = parser.parse_args(argv)
    from giten.verify import constants, enum_reuse, naming, constant_reviews
    jobs = ["--jobs", str(max(1, args.jobs))]
    commands = [
        ("retail constants", constants.main, ["--gate", "--macro-gate", *jobs]),
        ("fixed constants", constants.main, ["--view", "fixed", "--gate", *jobs]),
        ("named values", enum_reuse.main, jobs),
        ("naming", naming.main, jobs),
        ("file reviews", constant_reviews.main, []),
    ]
    failed = []
    for label, command, options in commands:
        status = command(options)
        print(f"[semantic-cleanup] {label}: {'OK' if status == 0 else 'incomplete' if status == 1 else 'input failure'}")
        if status:
            failed.append((label, status))
    print(f"[semantic-cleanup] {len(failed)} incomplete/failed audit(s)")
    return max((status for _label, status in failed), default=0)


if __name__ == "__main__":
    raise SystemExit(main())
