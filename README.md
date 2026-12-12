# Giten Megami Tensei: Tokyo Mokushiroku — source

Source for the 1999 Windows release of 偽典・女神転生 東京黙示録
(ASCII / Yū-Kikaku), `DDS.EXE`: the game logic in C and the Windows layer
in C++, built with Microsoft Visual C++ 5.0.

This branch is generated from [`main`](https://github.com/sushi-shi/giten-decomp).
Both builds are checked against the corresponding reconstruction builds.
Matching is incomplete. Rendering and gameplay remain unverified.

The bug fixes are kept beside the retail code under two flags. `GITEN_COMPAT`
covers crashes, undefined behaviour, frame pacing and differences between
Windows, drivers and Wine. `GITEN_BUGFIX` covers defects in the game logic,
such as dropped input and soft-locks, and implies `GITEN_COMPAT`. A plain build
defines neither and follows the original code paths.

## Build

On x86-64 Linux with Nix flakes enabled, supply:

- Microsoft Visual C++ 5.0 SP3 and the DirectX 6 SDK, laid out as
  `msvc/{bin,include,lib}` and `dx/{Include,Lib}` in one directory;
- your original `DDS.EXE`, whose resource payloads are extracted into the
  build and compiled with the recovered `src/Giten/Giten.rc`;
- the authentic DirectX Foundations 6.1 SDK `dxguid.lib` and original disc-root
  `MSVCRT.DLL`, matching the identities in `build.json`.

No game content, SDK library, or runtime DLL is part of this repository.

```sh
nix develop
python3 build.py --toolchain /path/to/toolchain --exe /path/to/DDS.EXE \
  --library dxguid.lib=/path/to/dxguid.lib --runtime /path/to/MSVCRT.DLL
python3 build.py --toolchain /path/to/toolchain --exe /path/to/DDS.EXE \
  --library dxguid.lib=/path/to/dxguid.lib --runtime /path/to/MSVCRT.DLL --fixes
```

The first command writes the retail build to `build/DDS.EXE`, the second the
build with the bug fixes to `build/fixes/DDS.EXE`. `GITEN_TOOLCHAIN` and
`GITEN_RETAIL_EXE` can stand in for the two options.

`build.json` records the original compiler profiles, reviewed object order,
link flags, and pinned library/runtime identities. `build_support/` provides
the resource readers and Wine tool drivers used by the standalone build.
LINK runs with the verified native CRT in a separate build prefix.

## Visual Studio

Install the Desktop development with C++ workload and enable Nix flakes in
your default x86-64 WSL distribution. Put the same inputs under the checkout
where WSL can read them.

```text
build/local/DDS.EXE
build/local/toolchain/msvc/{bin,include,lib}/
build/local/toolchain/dx/{Include,Lib}/
build/local/lib/dxguid.lib
build/local/runtime/msvcrt.dll
```

Open [vs/Giten.sln](vs/Giten.sln), select **Retail** or **Fixes** for Win32
and build the solution. Visual Studio runs the same `build.py` through WSL.
The output is `build/vs/Retail/DDS.EXE` or `build/vs/Fixes/DDS.EXE`.
Clean removes only the selected configuration's output directory.

## Run

Put the built `DDS.EXE` in an installed game directory, beside its data
files. The game reads its device settings from the `DevConfig` value under
`HKCU\Software\ASCII\GITEN_DDS`, which the original `CONFIG.EXE` writes;
without it the game exits before opening a window. Under Wine, run it with a
Japanese locale (for example `LANG=ja_JP.UTF-8`) so that its Shift-JIS text is
read as such.

## Regeneration

Make changes on `main`. Each regeneration replaces this branch with a
single commit that records the corresponding `main` revision.
