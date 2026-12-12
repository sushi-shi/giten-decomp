"""Build DDS.EXE with Microsoft Visual C++ 5.0 under Wine.

    python3 build.py [--toolchain DIR] [--exe DDS.EXE] [--fixes] [-j N]

Every unit in build.json compiles with its own flags; link.exe then links the
objects, in build.json's order, with the C runtime, the Win32 and DirectX 6
import libraries and the resources of your original DDS.EXE.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import json
from datetime import datetime, timezone
import os
import subprocess
import sys
from pathlib import Path

from build_support import ToolError
from build_support import wine as era_wine, link as era_link
from build_support.resource_tree import read as resource_tree
from build_support.resource_payloads import payload_files, write as write_payloads
from build_support.import_contract import Import, reconstruct

ROOT = Path(__file__).resolve().parent


class BuildError(RuntimeError):
    pass


def find(directory: Path, name: str) -> Path:
    """A file by case-insensitive name: the toolchain mixes CL.EXE and cl.exe."""
    if directory.is_dir():
        for path in directory.iterdir():
            if path.name.lower() == name.lower():
                return path
    raise BuildError(f"{name} not found in {directory}")


class Wine:
    def __init__(self, prefix: Path, msvc: Path, dx: Path):
        os.environ.update(WINEPREFIX=str(prefix), MSVC_DIR=str(msvc), DXSDK_DIR=str(dx),
                          WINEDEBUG="fixme-all,err-kerberos", WINEDLLOVERRIDES="mscoree,mshtml=")
        era_wine.init_prefix()

    @staticmethod
    def path(path: Path) -> str:
        return era_wine.winepath(path.resolve())

    def run(self, argv: list[str], *, cwd: Path, expect: Path, timeout: float = 600) -> str:
        expect.unlink(missing_ok=True)
        output, status = era_wine.run(["wine", *argv], cwd=cwd, success=expect, timeout=timeout)
        if not expect.exists():
            tail = "\n".join(output.strip().splitlines()[-20:])
            raise BuildError(f"{Path(argv[0]).name} did not produce {expect.name} (rc={status}):\n{tail}")
        return output


def compile_resources(exe: Path, out: Path, script: Path, includes: list[Path], wine: Wine,
                      msvc: Path) -> Path:
    payloads = out / "rsrc"
    write_payloads(payload_files(resource_tree(exe).leaves), payloads)
    res = out / "DDS.res"
    wine.run([str(find(msvc / "bin", "rc.exe")),
              *(f"/i{wine.path(path)}" for path in [script.parent, *includes, payloads]),
              f"/fo{wine.path(res)}", wine.path(script)], cwd=out, expect=res)
    return res


def libraries(manifest: dict, overrides: list[str], wine: Wine, out: Path) -> list[str]:
    pinned = {row["library"].lower(): row for row in manifest["static_libraries"]}
    supplied = {}
    for option in overrides:
        name, separator, path = option.partition("=")
        name = name.lower()
        if not separator or name not in pinned or name in supplied:
            raise BuildError(f"unknown, duplicate, or malformed --library: {option}")
        supplied[name] = Path(path)
    resolved = {}
    for name, spec in pinned.items():
        path = supplied.get(name, ROOT / spec["artifact"])
        data = path.read_bytes()
        if len(data) != int(spec["archive_size"]) or hashlib.sha256(data).hexdigest() != spec["archive_sha256"]:
            raise BuildError(f"authentic {name} size/hash mismatch: {path}")
        resolved[name] = f'"{wine.path(path)}"'
    integer_fields = {"dll_order", "lookup_order", "hint_or_ordinal"}
    imports = [Import(**{key: int(value) if key in integer_fields else value
                         for key, value in row.items()}) for row in manifest["imports"]]
    for order in sorted({spec.dll_order for spec in imports}):
        group = [spec for spec in imports if spec.dll_order == order]
        source = next((path for directory in (era_wine.dxsdk_dir() / "Lib",
                                             era_wine.toolchain_root() / "lib")
                       if (path := era_wine.find_ci(directory, group[0].sdk_library))), None)
        if source is None:
            raise BuildError(f"missing authentic SDK archive: {group[0].sdk_library}")
        payload, proof = reconstruct(source, group)
        if proof["changed_bytes"]:
            generated = out / "lib" / group[0].sdk_library.lower()
            generated.parent.mkdir(parents=True, exist_ok=True)
            generated.write_bytes(payload)
            resolved[group[0].sdk_library.lower()] = f'"{wine.path(generated)}"'
    return [resolved.get(name.lower(), name) for name in manifest["libraries"]]


def main(argv=None) -> int:
    manifest = json.loads((ROOT / "build.json").read_text())
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--toolchain", type=Path, default=os.environ.get("GITEN_TOOLCHAIN"),
                        help="directory holding msvc/{bin,include,lib} and dx/{Include,Lib} "
                             "(default: $GITEN_TOOLCHAIN)")
    parser.add_argument("--exe", type=Path, default=os.environ.get("GITEN_RETAIL_EXE"),
                        help="your original DDS.EXE, whose resources are linked in "
                             "(default: $GITEN_RETAIL_EXE)")
    parser.add_argument("--runtime", type=Path, default=os.environ.get("GITEN_LINK_RUNTIME"),
                        help="original DDSWIN MSVCRT.DLL, validated against the build contract")
    parser.add_argument("--library", action="append", default=[], metavar="NAME=PATH",
                        help="authentic static-library override (e.g. dxguid.lib=/path/dxguid.lib)")
    parser.add_argument("--out", type=Path,
                        help="output directory (default: build, or build/fixes with --fixes)")
    parser.add_argument("--prefix", type=Path, default=os.environ.get("WINEPREFIX"),
                        help="Wine prefix (default: $WINEPREFIX, else build/wineprefix)")
    if manifest.get("fixes"):
        parser.add_argument("--fixes", action="store_true",
                            help="build with the bug fixes (" + " ".join(manifest["fixes"]) + ")")
    parser.add_argument("--compile-only", action="store_true", help="stop before linking")
    parser.add_argument("-j", "--jobs", type=int, default=min(4, os.cpu_count() or 1))
    args = parser.parse_args(argv)
    try:
        if args.toolchain is None:
            raise BuildError("no toolchain: pass --toolchain or set GITEN_TOOLCHAIN")
        if args.exe is None and not args.compile_only:
            raise BuildError("no original DDS.EXE for the resources: pass --exe or set "
                             "GITEN_RETAIL_EXE (or use --compile-only)")
        msvc, dx = args.toolchain / "msvc", args.toolchain / "dx"
        fixes = getattr(args, "fixes", False)
        out = (args.out or ROOT / ("build/fixes" if fixes else "build")).resolve()
        objects = out / "obj"
        objects.mkdir(parents=True, exist_ok=True)
        wine = Wine((args.prefix or ROOT / "build/wineprefix").resolve(), msvc.resolve(), dx.resolve())
        cl = find(msvc / "bin", "cl.exe")
        includes = [ROOT / name for name in manifest["include"]] + [dx / "Include", msvc / "include"]
        defines = manifest["fixes"] if fixes else []

        def compile_unit(unit: dict) -> Path:
            obj = objects / f"{unit['name']}.obj"
            wine.run([str(cl), *(f"/I{wine.path(d)}" for d in includes), *unit["flags"],
                      *defines, f"/Fo{wine.path(obj)}", wine.path(ROOT / unit["source"])],
                     cwd=objects, expect=obj)
            return obj

        units = manifest["units"]
        with concurrent.futures.ThreadPoolExecutor(max(1, args.jobs)) as pool:
            futures = {pool.submit(compile_unit, unit): unit for unit in units}
            failed = []
            for done, future in enumerate(concurrent.futures.as_completed(futures), 1):
                unit = futures[future]
                try:
                    future.result()
                    print(f"[{done}/{len(units)}] {unit['source']}", flush=True)
                except BuildError as error:
                    failed.append(f"{unit['source']}: {error}")
        if failed:
            raise BuildError("\n".join(failed))
        if args.compile_only:
            return 0

        res = compile_resources(args.exe, out, ROOT / manifest["resource_script"], includes, wine, msvc)
        exe = out / "DDS.EXE"
        link = manifest["link"]
        link_units = units
        if fixes:
            by_name = {unit["name"]: unit for unit in units}
            link_units = [by_name[name] for name in link["fixes_order"]]
        response = out / "DDS.rsp"
        response.write_text("\n".join([
            f'/OUT:"{wine.path(exe)}"', f'/MAP:"{wine.path(out / "DDS.map")}"', *link["flags"],
            f'/LIBPATH:"{wine.path(dx / "Lib")}"', f'/LIBPATH:"{wine.path(msvc / "lib")}"',
            *libraries(link, args.library, wine, out),
            *(f'"{wine.path(objects / (unit["name"] + ".obj"))}"' for unit in link_units),
            f'"{wine.path(res)}"']) + "\n")
        stamp = era_link.pe_stamp(args.exe)
        clock = datetime.fromtimestamp(stamp, timezone.utc).strftime("%Y-%m-%d %H:%M:%S")
        output = era_link.link([f"@{wine.path(response)}"], cwd=out,
                               expect=[exe, out / "DDS.map"], at=clock,
                               native_runtime=True, runtime=args.runtime)
        duplicates = [line for line in output.splitlines() if "LNK4006" in line]
        if duplicates:
            exe.unlink()
            raise BuildError("duplicate symbols:\n" + "\n".join(duplicates))
        print(f"{exe} ({exe.stat().st_size:,} bytes)")
        return 0
    except (ToolError, BuildError, OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        print(f"build.py: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
