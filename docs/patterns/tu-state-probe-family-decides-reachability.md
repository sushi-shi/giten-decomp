# Translation-unit context can change an unchanged function

The detailed backend mechanism and numerical experiments below are retained
investigation notes. Reproduce the minimal pair and IL controls with the pinned
MSVC 5.0 SP3 toolchain before treating their exact offsets, counts, or hash
formula as established. The observed sensitivity to enum declarations and
includes already informs the current MAX policy; cleanup does not depend on
proving this proposed mechanism.

Signature: an unchanged function differs from retail, or from its own exact
bank, only in the order of the two operands of a commutative operation: two
independent loads exchanged, `[eax+ecx]` against `[ecx+eax]`, the registers of
`imul ecx, edx` against `imul eax, edx`, or two equal call products evaluated
in the other order. Calls, constants, branches and referents agree. Adding or
removing an unrelated declaration anywhere earlier in the unit flips it.

## Proposed mechanism: c2 sorts commutative operands by a symbol-number hash

The front end (`c1.dll` for C, `c1xx.dll` for C++) numbers every symbol of the
translation unit from one counter, in source order. These numbers (handles)
are what the IL passes to `c2.exe`; the `gl` stream's header (u32 at offset 7)
holds the final count. `c2.exe` numbers the symbols it creates itself, such as
the copies of an inlined callee's parameters and locals, upward from that
final count, continuing through the unit.

Before code generation, `optimize.c` in `c2.exe` (VC5 SP3, VAs `0x4071f1` and
`0x40516b`) sorts the operand list of each commutative operator node with a
stable list merge sort (`0x40922a`) and the comparator at `0x408d58`. The sort
is descending on a 32-bit key at node `+0xc`, built by `0x405301`/`0x4053bf`:

| bits | content |
| --- | --- |
| 31-24 | rank: the operands' maximum, plus one when two operands tie at it; calls add 7 |
| 23-16 | number of variable leaves (constants count zero) |
| 15-0 | hash: a variable leaf's handle (`h ^ h >> 16`); an integer constant's value; for an inner node, the XOR of its operands' hashes and its opcode |

A compiler temporary that holds an expression inherits that expression's key.
The first operand after sorting is evaluated first and becomes the
destination of a two-operand instruction (`imul ecx, edx`), the base register
of `[base+index]`, or the first product of a sum.

Two consequences follow:

- Between two plain variables the one with the higher handle, the one
  declared later, comes first. `ga * gb` and `gb * ga` compile identically;
  exchanging the declarations `extern int ga, gb;` exchanges the loads.
  Retail's order of such a pair is direct evidence of declaration order, like
  [local declaration order](local-declaration-order-decides-spill-reload.md).
- Subtrees with equal rank and leaf count compare by hash. The decisive bit is
  the highest bit in which the two hashes differ, and the outcome flips with
  period `2^(b+1)` as the handles shift. Opcodes are `0x11d`-`0x14x`, so a
  side with one more operator (a sign extension, an add of a constant)
  differs in bit 8: the order then holds for 256 consecutive counts and
  reverses for the next 256. Two siblings with the same operator, such as
  `(i16)from` and `(i16)to`, differ only in low bits and flip with periods of
  2 to 16. Identifier names play no part; renaming every identifier leaves
  the boundaries unchanged.

## Minimal pair

Profile `c`, nothing else in the file:

```c
typedef unsigned char u8;
/* N lines: extern int dK; */
u8* HandleReadPtr(int handle);
extern int s_table;
short GetClass(short race) {
    const u8* classes = HandleReadPtr(s_table);
    return classes[race];
}
```

N = 172 emits `movzx ax, byte ptr [ecx + eax]` and N = 173 emits
`movzx ax, byte ptr [eax + ecx]`; the first form returns at N = 429. With
N = 0, `race` has handle 83 and `classes` 87. The sorted address operands are
`classes` (hash = its handle) and the sign extension of `race` (hash =
handle XOR opcode `0x135`). At N = 173 `race` reaches handle 256: bit 8 of
the extension's hash clears and `classes` sorts first. The period is 512
handles. `GetRaceClass` in `fieldobj.c` is this function; its retail form
needs bit 8 of `race`'s handle clear, which a top-of-file shift of 156-411
(mod 512) declarations gives in the current unit.

Reported causal checks to reproduce with the pinned toolchain:

- `/d1il<prefix>` captures the `ex`/`gl`/`in`/`sy` streams; `/d2il<prefix>`,
  or running `c2.exe -il <prefix> -f x.c -W 1 -G5 -dos -Gs4096 -ML -Fo<obj>`
  directly, replays them. At a boundary the two captures differ only by the
  handle renumbering and the source-line records; each replays to its object.
- Rewriting one local's handle in a capture (its `sy` record and its u16
  references in `ex`) and replaying flips the operand order, and the
  comparator receives keys whose low 16 bits are that handle.
- A copy of `c2.exe` whose comparator discards bits 15-0 (load both keys,
  shift each right by 16, continue at `0x408d5e`) makes the order independent
  of the count: inserting 0-1023 `extern int` lines at the top of any of 23
  game units then changes no function, while the stock compiler changes one
  to six functions in 16 of them.
- A copy whose two handle reads in the hash (`mov eax,[edx+0x28]` at
  `0x40548e`, `mov eax,[eax+0x28]` at `0x4054b8`) add k to every handle
  reproduces inserting k declarations at the top of the file exactly: for
  `fusion.c`, all 114 functions agree with the real insertions at every k
  from 0 to 1023. This experiment suggests a way to evaluate a hypothesis
  about the original declarations (k more symbols from a given handle onward) from one captured
  IL without editing source.

The historical 511-handle period measured on another VC5 project used
seven-handle struct probes (73 x 7 = 511); the period is 512 handles.

## What the count includes

Measured from the `gl` high-water with profile `c`: one handle for each newly
opened header (a guarded header opened again adds none), object declaration
or definition, typedef, struct/union/enum tag (members are free; an anonymous
enum still has a tag), enumerator, and prototype, plus one per named
prototype parameter and one more for two or more parameters. A function
definition adds two, the same parameter costs, one per local and string
literal (duplicates included), and one per label, including the labels of
control flow: `if` adds one, `if`/`else` or
`||` two, a loop with `break` three or four, a three-case `switch` seven; a
conditional expression adds none. Macros add nothing. Under `c1xx.dll` a
struct or class definition costs seven and a prototype two.

So a function moves when any of these change before it: a header's
declarations or enumerators, an include, a prototype's parameter names, or an
earlier function's parameters, locals, literals or control-flow spelling
(`if (a && b)` and nested `if`s differ by one label). A function whose
operands include an inlined callee's copies also moves with the total count of
the unit, including declarations after it: in a C file with a `static
__inline` helper inlined into `GetClass` above, appending 269 `extern int`
lines after the function flips the order. Expressions added to an earlier
body without symbols leave later functions unchanged.

A banked exact match of a hash-sensitive function therefore holds for a
window of declaration counts, often half of them. One added enumerator in
`<Game/AreaMap.h>` changed eight units; one `#include` of an empty header
changed twelve; three `#define`s changed none. The `$S`/`$T`/`$SG`/`$L`
suffixes in object symbol names are the same handles.

## Reverse use

1. Classify: the residue is one commutative operand order and everything else,
   including referents, agrees.
2. If both operands are plain variables, retail's order says which was
   declared later. Move that declaration; the result does not depend on the
   rest of the unit.
3. Otherwise, insert N unused `extern int` lines at the top of a scratch copy
   for N = 0..1023 and record where the function is exact. The windows give
   the decisive bit and the handle residue retail had, modulo the period.
   Inserting before the function instead shifts only its own symbols, which
   separates comparisons against header globals from those among locals.
   When the decisive bit is high the window is far away: `SetTextPlaneColor`
   in `font.cpp` ORs `(color << 4)` with `(attr & 0xff0f)`; the constant
   makes the two hashes differ first in bit 15, so retail's order needs
   `attr`'s handle at or above 32768. The unit matches only with 3166 to
   35933 more symbols before the function, which is why a probe of 600
   seven-handle class definitions found it and a short sweep did not.
4. A window says how many symbols the original unit had before the function,
   modulo 512 or less, not which. Keep a source change only when other
   evidence establishes those symbols; a change that merely lands in the
   window is a probe. Never retain probe declarations, includes or locals.

Probing whole hypotheses is cheap: compile every unit once under the
hypothesis and compare the sensitive functions. Removing
`WIN32_LEAN_AND_MEAN` from `<Win32.h>` (8001 more handles at `<windows.h>`)
made 14 such functions exact and 31 inexact, which is what an arbitrary shift
does; a correct account of the original headers has to move them together.

## Equal call products

A sum of products that each contain a call (`in->y * m(1, j) + in->z *
m(2, j) + ...`) is a commutative node whose operands tie on rank and leaf
count, so their order follows the hash (see [call-sum operand
order](call-sum-operand-order.md)). In `d3dapp.cpp`, with `ProjectVector`
written as `(y + z) + x + T`, inserting 0-47 declarations at the top gave
retail's `y, z` order for half of the counts in a pattern repeating every 16;
`MultiplyMatrix` swaps two calls the same way. Statement order inside one sum
cannot pin it.
