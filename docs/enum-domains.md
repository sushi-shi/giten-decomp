# Enum domains

A proven value domain is declared once, in a shared header, with the macros
of `include/Enums.h` and `include/EnumDomain.h`. The retail build sees
ordinary C enums and the original integer types, so records, codegen and C++
decorated names do not change.

## Declaring

| Macro | Use |
| --- | --- |
| `GZ_ENUM_BEGIN(Name)` / `GZ_ENUM_END(Name)` | A domain with no single narrow width. |
| `GZ_ENUM_BEGIN_SPLIT(Name, storage)` / `GZ_ENUM_END_SPLIT(Name)` | A domain stored at one retail width. |
| `GZ_ENUM_FLAGS_BEGIN(Name, storage)` / `GZ_ENUM_FLAGS_END(Name)` | A bit set; members combine with `\|`. |
| `GZ_ENUM_CONST_BEGIN(Name)` / `GZ_ENUM_CONST_END(Name)` | Encoding biases, masks, sentinels and counts; not a type. |

A domain needs its value set from compares, switch arms, stores and table
indices, and its names from what each value does: the handler a switch arm
runs, a string or trace the code prints, a resource the value selects. Name
the proven members only and leave the rest numeric under an
`@identity-TODO`. A range test compares against a `_FIRST`/`_LAST` or
`_BEGIN`/`_END` marker, never a member.

## Using

`GZ_ENUM_STORAGE(Name, storage)` types a field, global or table at the
domain's declared width. `GZ_ENUM_PARAM`, `GZ_ENUM_RETURN` and
`GZ_ENUM_LOCAL` type a parameter, return value or temporary whose retail
width is evidenced separately. Every declaration of a function spells its
annotations alike, and a header only names a domain that its own includes
declare.

`giten verify enum-domains` (fast tier) checks that storage widths agree
with the declaration, that storage names a declared domain rather than a
constant group, that headers hold no bare `enum` blocks, and the range-test
naming rule.

The [enum reuse review](enum-reuse.md) compares evaluated values across
domains and records which equal-value declarations actually share a type.

Result sentinels can overlap valid domain members. `LastConditionIn` returns
the last held member of its list, or `CONDITION_LIST_NO_MATCH` (zero). That
sentinel overlaps `CONDITION_ASH`; it does not use `CONDITION_NONE` (-1).
Its fatal and blocking wrappers inherit the ambiguity, and their truth-tested
callers retain retail behavior. `HasCondition(..., CONDITION_ASH)` tests the
actual bit and has no such ambiguity. Keep the result sentinel and condition
identity distinct in source even though their values are equal; replacing the
sentinel with ash or changing it to -1 would misstate or alter the contract.

## Packed flag conditions

`FLAG_BANK_MASK`, `FLAG_NEGATE`, `FLAG_INDEX_MASK`, and `FLAG_INDEX_SHIFT`
describe the bank, encoded negation, and high-byte index of a flag word.
`ReadFlagOperand` returns a native signed word in `FlagOperandNegation`;
its decoded -1 is distinct from the encoded `FLAG_NEGATE` bit and from a
bit-change operation. `IsEventFlagConditionFalse` and
`IsFlagWordConditionFalse` return the complement of the flag state XOR its
negation. The encounter selector intentionally has a different truth table:

| Flag set | Negated | Condition false | Encounter word allowed |
| --- | --- | --- | --- |
| No | No | Yes | Yes |
| No | Yes | No | No |
| Yes | No | No | Yes |
| Yes | Yes | Yes | Yes |

Both word predicates substitute a set flag for the special bank/index pair
0x7f/0xff before applying their own truth table. The separate bank/index
predicate has no such substitution. Keep the fusion, learning, encounter,
script-entry and branch callers' respective use of these results; they do
not establish one shared gameplay permission policy.

System-bank aliases also have separate roles. `CONDITION_BITMAP_BYTES` names
the complete bitmap copied by `CopySystemConditionBits`, including its unused
tail bits. `GetSystemFlagWord` captures the entire first word, including
variable set marks and auxiliary flags. `RestoreSystemVariableFlags` restores
only the marks for `SCRIPT_SYSTEM_VAR_FIRST` through the eight system-variable
slots. MSB-first bits within little-endian bytes put indices 18..25 at word
mask 0xc03f0000; `SYSTEM_VAR_FLAGS_KEEP_MASK` preserves its complement,
0x3fc0ffff. The saved frame retains the whole word, while restoration retains
all current flags outside those eight marks.

## Codegen constraint

cl 5.0's output depends on the declarations a unit reads. An added
enumerator or `#include` renumbers them and can move unrelated functions,
while macros and the storage annotations above do not
([measurement](patterns/tu-state-probe-family-decides-reachability.md#enumerators-and-includes-count-macros-do-not)).
Such a move in a function you did not edit keeps its MAX, so it never blocks
a proven domain. Edited functions do reset MAX to CUR: when naming constants
in bodies, rebank any function whose CUR was below MAX (a probe-banked or
TU-dipped row) under its probe.

## Constants work list

`giten verify constants` lists numeric spellings exposed by the translation-unit
AST in `src/` and `include/`; each is open until it is written as a name (an
enumerator, a named macro, `NULL`, `true`/`false`) or `config/constants.tsv`
keeps it numeric with a reason. `--list [FILTER]` prints the open ones for a
file or owner, `build/gen/constants_open.tsv` holds them all, and the committed
floor of open AST constants never rises. This floor excludes ledger-kept
numeric sites, including those whose reason still says `@identity-TODO`;
`--deferred-list [FILTER]` lists those sites and `build/gen/constants_kept.tsv`
records the matching reason for every kept site. Macro replacement lists
have a [separate source-spelling census](todos/macro-literals.md).

Keep rows contain file, owner, spelling, group, detail and reason fields.
An optional seventh field restricts the compilation view to `retail` or
`fixed`; an omitted field or `*` applies to both. A restricted row can keep
only sites in that view and is checked for staleness when that view is audited.
Rules still use the first matching row, so a shadowed applicable row remains
stale. Use view qualifiers for actual conditional branches, not to suppress
an unresolved site in the other build.

Numeric arguments written at a macro call belong to the AST census at their
spelling locations, including repeated arguments. Numbers from the macro's
replacement list stay in the separate macro census. Newly recovered argument
sites require review of every expansion before a semantic substitution;
`--fix` does not automatically replace them from one destination's type.
Argument positions, direct-value types, comparison operands and loop roles
follow the AST ancestor path. Macro-expanded siblings can share source
locations and extents; those locations do not establish which operand owns
a literal. The constants classifier and destination-identity audit use the
same expression identity and ancestry checks.

Each AST site also records a `context_key` and readable `context_label` for
the declaration receiving its value. `build/gen/constant_contexts.tsv` groups
sites by that identity. Arithmetic, bounds, and bitwise operations remain in
the key so a mask used to form an argument is distinct from a direct argument
value. Shared destinations are review leads: an integer transport or generic
buffer API can legitimately carry several unrelated domains.

## Review coverage in both source views

`giten verify constants --view fixed` writes separate `_fixed` reports and
never changes the retail floor. An explicit fixed-view gate requires all
fixed sites to be accounted for. Both views write source/compile-database
coverage manifests.

`giten verify constant-reviews` checks the per-file checklist in
`config/reviews/constants.tsv` against those current manifests, AST sites,
and macro dispositions. `--init-ledger` seeds missing coverage as pending;
`--extend-ledger` appends new files. Completed reviews bind the file and its
local header closure to the checked views. Deferred identities require
`reviewed-deferred`, a bounded evidence note, and the next witness. A clean
literal floor does not mark a file reviewed automatically.

## Script variable contracts

The long-variable array has `SCRIPT_LONG_VAR_COUNT` (26) `u32` elements.
Its arithmetic accumulator and operands are native `i32`; transport through
the getter/setter preserves those bits. `ReadLongVarIndex` ignores a kind byte
and sign-extends the following byte, so `0xff` becomes
`SCRIPT_LONG_VAR_NONE` and bytes `0x80..0xfe` also produce invalid negative
indices. Invalid getters return zero; invalid setters return the supplied
value without writing. Set marks are independent of values: writing zero
sets the mark, while clearing a variable clears its value and mark.

`LongOperandMode` selects operand placement. Exactly zero consumes an explicit
script value; every nonzero native mode obtains the selected variable. The VM
uses the named representatives zero and one. Division substitutes one for a
zero divisor; remainder does not. Percentage calculation multiplies the
signed accumulator by 100 before division. Preserve these retail contracts,
including native arithmetic and conversion behavior.

Indices `SCRIPT_SYSTEM_VAR_FIRST` (18) through 25 form the
`SCRIPT_SYSTEM_VAR_COUNT` (eight) element call-frame snapshot. Saving captures
the full first system flag word; restoring changes only those eight variables
and their set marks. Store/load/exchange frame-local operations preserve that
subset even when other marks change between transfers.

The independent `g_scriptVars` array has `SCRIPT_VAR_COUNT` (256) `i32`
elements. Its serialization counts elements and returns missing elements;
flag-bank serialization instead returns missing bytes. These two variable
families do not share storage or set-mark semantics. Original TU ownership
remains deferred where the source marks it unproved.

## Condition-action script and flag encodings

`RunConditionActionScript` evaluates the actor's action conditions through the
condition-action script. With no active action condition it resets that actor's
condition-action tick count and returns native word minus one without running
the VM. Otherwise it clears per-character flags 17 through 22 in order, clears
scratch bank 12, starts file `0xdb` at entry zero with an unbound ordinary script
context, clears script long variables, and steps until the VM returns a negative
word. It performs the existing deferred-character/context cleanup before reading
the result. Callers establish the global actor ID and separately adjust/apply
the returned action. The helper does not bind the supplied actor to the context;
additional VM side effects depend on the script and remain unproved here.

`ReadConditionActionFlags` reads system bank 15, without clearing it. Descending
source bits 31, 30, 29 and 28 become result bits 3, 2, 1 and 0 respectively.
Source bit 27 adds mask 16 and source bit 26 adds mask 32. The script runner
then separately tests per-character flag 31 and adds mask 64. These source flag
indices, result masks, scratch-bank selector and system-bank selector are
different representations. Preserve the ordered packing and native signed-word
return; the complete disc script protocol is still needed to name its modifiers.

The runner's six clear operations and the party scheduler's set/clear operations
use `BitChangeMode`. Their operation words are proven independently of their
flag indices. `ChangeCharacterFlag` forwards the character's owned flag buffer,
index and operation once to `ChangeBit`, returning the previous bit state. It
retains unchecked native index/word transport and sign dispatch for noncanonical
operation words. The reviewed callers discard that previous-state result.

Party scheduling sets per-character flag 32 after adjusting a condition action,
before marking it ready. The ready-turn path tests it to suppress a second script
evaluation, then clears it before prompt/action setup. Field-object movement
also uses index 32 in the shared storage. Do not assign one domain identity to
these uses from their equal index alone: recover the context-specific script
readers/writers first. Flags 17 through 22 and 31 likewise remain explicit
deferrals pending that evidence.

## Numeric helper contracts

`RandomAverage(lo, hi, samples)` increments the signed-word `samples` input
before drawing. Zero requests one draw, one requests two, and so on for the
supported positive count range. Both the accumulated sum and `hi-lo` narrow to
`i16`; `RandomUpTo` then narrows its range to `u8`. The apparent `lo..hi`
interval therefore does not describe arbitrary out-of-range inputs. Keep the
retail narrowing, modulo bias, and invalid-count behavior.

`RandomPercent(value, lo, hi)` returns a scaled value. It draws a percentage
in the offset interval `100+lo..100+hi`, multiplies before dividing by 100,
and increments only when the signed remainder is at least 50. Negative
remainders retain truncation toward zero. This differs from `RoundToInt`,
which rounds representable finite halves away from zero. `RoundToShort`
performs the integer conversion before saturating to the signed-word range.

`CappedIncrease` and `CappedDecrease` return allowed changes; their callers
apply those changes to storage. They do not repair a value already outside
the relevant bound. `ClampDelta` also returns a displacement, rather than a
final position. Ordinary clamp helpers test the lower bound first; the delta
helper tests the upper bound first. Preserve those priorities for reversed
bounds instead of silently sorting them.

`Direction4` chooses north for a zero vector. Exact diagonal ties choose
north above the origin and south below it. `GridDistance` uses the maximum
absolute coordinate difference, with the existing signed-word narrowing.
`FilterTextMarks` returns a borrowed shared buffer; zero `keepMarks` stops at
Shift-JIS `＠`, while any nonzero value skips the mark and continues copying.

## List and handle result contracts

Pointer-list nodes begin with `next`/`prev` pointers. `ListAppend` takes the
address of the head pointer and returns the previous tail, or that pointer
storage when the list was empty. The first node's `prev` points to the same
head-pointer storage, so unlinking it updates the caller's head.
`ListUnlink` and `ListPopLast` return detached nodes without freeing payloads.

Handle-list nodes instead begin with two `i32` handle links. Appending returns
the resulting head handle; popping writes the detached tail through its output
parameter and returns the remaining head. `HandleListUnlink` clears the
removed node's links and returns the remaining head, without freeing the
node's memory. The two list families retain their separate ABIs and results.

`FreeHandle` frees a nonzero handle's payload, clears its table entry and
returns `HANDLE_NONE` as an `i32` handle. Existing callers assign that result
back to handle storage. `ClearHandle` returns the same sentinel after clearing
metadata, but does not free the payload. Neither result is a success Boolean.
Registration scans slots `HANDLE_FIRST` through `HANDLE_COUNT-1`; a full table
returns the empty handle without releasing the supplied pointer.

The table records size in a native word even when allocation requests use
`u32`. `GetHandleSize` recovers those low sixteen bits with an unsigned read mask,
`HANDLE_SIZE_MASK`; it does not recover a larger allocation's full byte count.
Single-block allocation and reallocation requests also narrow to `u16` at
their platform-helper boundary; array allocation multiplies its two native
word arguments before the metadata size narrows.
Read/write pointer wrappers borrow the same stored pointer without locking or
copying. The unused access wrapper's distinct purpose and the original utility
TU ownership remain explicitly deferred pending independent witnesses.

## Heap and legacy element pools

The platform heap helpers are declared together in `Mem/Alloc.h`.
`AllocCleared` takes two native word arguments; `AllocClearedLong` keeps a
word count and a full dword element size. Both allocate a byte array and clear
it when nonnull. `ReallocBlock` uses CRT reallocation with a word byte size;
`FreeBlock` preserves the observed scalar-delete referent and returns null.
The original owning platform TU remains an identity TODO.

The legacy element pools are separate from character HP/MP pools. Their
protocol names four pool entries, sixteen chunk-handle slots and 256 elements
per chunk. Allocation computes a ceiling quotient and uses the low-byte
remainder; lookup masks the chunk index to four bits and returns a chunk base,
without applying the element's within-chunk offset. The size table derives
four kinds of eight-row cells from their complete row types.

These Windows entries have no observed consumer. Their pointer-versus-handle
transport is contradictory, and the zero-result entry's signature/purpose is
unproved. Preserve those bounded identity TODOs, the accepted one-past-end
reset index, unchecked oversized chunk counts and orphan decoder storage.
Naming the protocol does not establish an original API signature or justify
repairing the unused implementation without an independent witness.

## Unidentified field reset and raw data spans

`ResetFieldCursors` is a provisional name. Its observed contract is two
sixteen-bit all-one stores, second represented word before first, called
during `ResetGameSession`. The stored pair has no observed source reader;
retail relocated references within its admitted extent are those two stores.
This does not establish cursor selectors, coordinate axes, mouse buttons,
or the original aggregate boundary. Its raw value and represented positions
remain explicit deferrals rather than a fabricated enum.

Two neighboring read-only spans are represented by `s_wallFrameOffsets` and
`s_panelValues`. The first contains one all-one word followed by fifteen
zero words; the second contains the ordered word values
6, 2, 4, 3, 5, 1, 6, 0, 4. These names, array boundaries, signedness and
purposes remain unresolved. Neither has an observed source consumer or
relocated reader within its admitted extent. The second representation's
nine elements do not justify reuse of `FieldPanelRowIndex` or its count.

Absence of relocated references does not rule out neighboring-base
arithmetic or whole-region copies. Recover those access paths and an
independent whole-object, record or lineage witness before assigning types,
owners or domains. The raw-byte checks support preservation of the current
representation; they do not certify recovery of the original declarations.

## Field panel checks and handler operations

`FieldPanelRowIndex` names the nine physical positions of the fixed field
panel, with native signed word boundaries retained by its parameter
annotations. Its count includes the first row stored in `Panel.rows`; the
owner stores the remaining count minus one rows directly after it.

| Physical position | Row handler | Stored row ID |
| --- | --- | --- |
| 0 | Reorder | 5 |
| 1 | Status | 8 |
| 2 | Skill | 3 |
| 3 | Item | 2 |
| 4 | DDS | 4 |
| 5 | Fight | 0 |
| 6 | Talk | 1 |
| 7 | Mapping | 7 |
| 8 | Menu | 6 |

The row IDs consumed by generic panel hit testing remain a separate encoding;
equal numbers do not make them physical positions. Generic panel helpers
continue to accept native row words for other panels. The field-specific
annotations add no bounds validation or storage/mangling change.

`SetFieldMenuMode` always enables reorder, status, menu and DDS in that order,
then adjusts the other five rows for its four named modes. An unrecognized
native mode still enables those four rows but leaves the five conditional
rows unchanged. Preserve this partial update rather than treating an unknown
mode as all enabled or all disabled; only `PANEL_INPUT_DISABLED` changes.

`ExchangeFieldPanelRowChecked` returns the previous normalized check state
before setting or clearing the requested field row. Its status-screen and
DDS-menu close callers discard that state and request clear. The standalone
`IsFieldPanelRowChecked` and generic `IsPanelRowChecked` queries do not mutate
state; they retain unchecked signed word indices.

`RunFieldPanelRowAndChangeFlags` snapshots the previous check, runs the row
handler, clears the supplied flag mask, then sets the supplied flag mask.
It ignores the handler's result and returns the snapshot even when the
handler is locked. A bit present in both masks ends set. The native 32-bit
check command is tested for equality to `BIT_CHANGE_SET`: exactly one
becomes set, and every other value becomes clear. This is not an arbitrary
nonzero Boolean test or a direct forwarding of the toggle operation.

`RunPanelRow` preserves the raw native word operation sent to the callback.
A handler lock on the panel or row returns the original row index without
calling the handler; there is no null-handler guard or input-disabled test.
`ApplyRowCheck` recognizes exactly `BIT_CHANGE_TOGGLE`, `BIT_CHANGE_CLEAR`
and `BIT_CHANGE_SET`. It ignores its value argument and returns the new
normalized check for toggle, false for clear, and true for set. Toggle also
clears the left-click latch; other mode words leave state unchanged and
return false. This exact decoder differs from `ChangeBit`'s sign decoder.

Automap close runs physical field row seven, whose handler is
`MappingRowHandler`, with the clear command and two `PANEL_FLAGS_NONE` masks.
The native index and command/mask boundaries remain separate; naming these
arguments does not prove the role of unrelated unused panel tables.

## Command panel flag exchanges

The two-row command panel has an input-disabled row zero with no handler
and a row one whose handler is `CommandRowHandler`. Its physical row index
is distinct from a panel flag mask or row ID, even though row one's ID also
happens to be one.

`ExchangeCommandRowHitTestSkip` and `ExchangeCommandRowChecked` read row one's
named flag, set it for any nonzero native word input or clear it for zero,
then return the previous normalized Boolean state. They preserve other
flags and do not toggle the flag or return the newly requested state.
Field encounter and world-map callers discard their results. The hit-test
skip mask causes `FindPanelRowAt` to omit that row; the checked mask remains
the panel row's check state, without inventing a separate gameplay status.

The shared `TestFlagBits`/`TestPanelRowFlags` queries return whether any
masked bit is set, not the mask itself or whether all bits are set. A zero
mask returns false. `SetPanelRowFlags` updates every bit in the supplied
mask and preserves the rest. These helpers retain unchecked pointers and
native signed row indices; the exchanges do not add bounds checks.

## Field object movement and refresh results

`ChoosePartySideMove` returns `MOVE_LEFT` or `MOVE_RIGHT` from the party's
signed lateral offset in the supplied facing. A zero lateral offset, whether
the party is ahead, behind or coincident, consumes a random bit and chooses
one of those two commands. It never reports a separate on-axis result.
The random-bit doubling and offset are a command-selection formula, not
another use of the numerically equal `MOVE_BACK` value.

`RequestFieldRefreshIfVisibleChange` requests a field refresh only when both
native word arguments are nonzero. Its Boolean result reports that request;
the helper neither redraws immediately nor determines visibility itself.
Its callers supply either a direction-change flag or true after an accepted
step. `FaceObjectToParty` changes facing without stepping and discards the
refresh result.

`StepObjectTowardParty` attempts a wrapped step relative to the party direction,
including the supplied backward or sideways command. An initial blocked
forward attempt can retry once on the chosen party side. The turn-change flag
is reset on each attempt, so the blocked return concerns the final attempt's
turn rather than accumulated changes. Successful offscreen movement can
return false; a blocked visible turn can return true. The stop policy tests
whether the object is already on the party cell before stepping away.

The accepted-step store of one to the unresolved actor word remains raw.
Spawning stores zero, but no source reader establishes a Boolean domain,
latch-clearing protocol or original role. Its evidence boundary remains in
the constants and naming ledgers; the movement review does not complete the
actor layout or the whole source file's literal review.

## Stat value bounds and scaling

[Stats.h](../include/Game/Stats.h) keeps character-stat value bounds (1–100)
separate from battle-stat value bounds (1–999) and percentage scaling factors.
These are scalar `GZ_ENUM_CONST_*` groups. They do not change the native
parameter types or turn stat values into stat-index enums. Battle bounds
apply to calculated accuracy, power, evasion and defense values; they do not
establish the limits of a training level.

Both value clamps consume `i16` and return `i32`. Their callers' word
conversions occur before clamping. `ClampCharacterStatSum` retains its
three-term addition and that final word boundary. `ScaleBattleStatPercent`
multiplies promoted signed words, divides by the percentage base with signed
truncation, then converts the quotient to the battle clamp's word input.
Widening the clamp would change large-quotient behavior: scaling 32767 by
150 produces 49150 before the word conversion, which the native clamp sees
as a negative value and floors to one.

`ApplyStatFlags` applies half and boost factors in independent ordered
branches, with each read, conversion, clamp and store preserved. When both
flags are set, a shown value of three becomes one after halving and remains
one after the boost. Combining the factors into a single 75-percent scale
would produce two and change the original behavior.

`GetStatRaiseClampDelta` reads the unchecked base-stat word, adds one and
narrows that candidate to `i16` before `ClampCharacterStatValue`. It subtracts
the clamped value and narrows the difference again for its `i16` return. The
callers test zero/nonzero, but the helper returns a difference rather than a
Boolean upper-cap predicate. A base value of minus one returns minus one;
zero and 99 return zero; 100 returns one. A base value of 32767 wraps the
candidate to minus 32768 and the returned difference to 32767. Preserve both
word boundaries and the lower clamp.

`CountRaisableStats` counts zero deltas from `STAT_INTUITION` up to, but not
including, `STAT_FORTUNE`. `ResolveRaisableStat` first requires that count to be
nonzero, returning `RAISABLE_STAT_NONE` otherwise. Any negative selector draws
one sample in inclusive `STAT_INTUITION` through `STAT_CHARM`; a rejected
candidate redraws from the same interval. A supplied nonnegative selector is
tested directly without an upper-bound check, so fortune can be returned when
the initial count gate passes even though fortune is excluded from both the
count and random interval. Keep the selector and return as native words rather
than a closed `CharacterStat` return domain. The output sentinel minus one is
separate from the input rule accepting every negative word as a random request.

## Scene-cell copies and script selection

`SetSceneCell` and `GetSceneCell` copy `SCENE_CELL_BYTE_COUNT` bytes in
increasing byte order. The setter copies into the shared scene-cell buffer;
the getter copies out and returns the caller's pointer. `OpSaveSceneCell`
allocates that many byte elements, copies the current record into the handle,
and stores the handle in a script long variable. Preserve the fixed width,
byte loops and unchecked pointers. The source can be any of the native cell
record forms; using the size of one reconstructed cell type would change
the copy. The equally sized video-state buffers have a separate unresolved
layout and do not share this record-width constant.

The save command allocates and copies before passing the handle to the
long-variable setter. That setter validates the index and marks a valid
variable's system-bank flag. An invalid index suppresses the store but does
not undo the earlier allocation; the save command ignores the setter's
return and adds no handle cleanup.

`SetSceneScriptFromCell` accepts two native signed word byte offsets into
that buffer. It reads unsigned bytes, promotes them to the native word
arguments, and calls `SetSceneScript`. Ordinary and frozen cell-event paths
use the event offset pair 7/8; fading cell scenes use the separate pair 5/6.
The world-event caller uses its proven record member offsets. These scalar
offsets are distinct from the script and entry identifiers stored at them,
and from other scene-cell fields with equal numeric offsets. Preserve open
offset inputs, unchecked indexing and the original argument expressions.

`SetSceneScript` stores both word identifiers without validating them or
starting execution. Its direct callers can supply values wider than a byte,
so the stored identifiers remain native words. `PushFieldTextScene` sets
those identifiers and then pushes the field-text-scene game state. It does
not execute the script synchronously; the scene state handlers start it
later. Neither setter changes the copied record or owns script storage.

## World-map event preparation

`MarkWorldMapEventSpot` converts absolute world coordinates into a block
index and signed block-local remainders, then marks that position without
looking up an event. The stored `s_markedEventListIndex` combines the block
index with the low map-layer bit using `WORLD_MAP_EVENT_LISTS_PER_BLOCK`.
It is not merely the current map layer. The event lookup uses the same
encoding to select an unchecked byte-offset entry in the loaded table.

`PrepareNearbyWorldMapEvent` examines only that selected list, in record
order. Its inclusive rectangle extends `WORLD_MAP_EVENT_TRIGGER_RADIUS`
pixels on each side of the local position; it does not inspect neighboring
block lists. Native word conversions and signed comparisons remain intact.
`WORLD_MAP_EVENT_LIST_END_X` terminates the list by the x word alone. A
nonzero flag bank or index enables the flag check; a set flag suppresses the
record, while a zero/zero pair bypasses that check.

An eligible nearby record matching the marked list index and coordinates
preserves the mark but does not end the search. The first eligible unmarked
record replaces all three mark words, copies its complete sixteen-byte
record into the scene cell, selects the script and entry bytes through
their `WorldMapEvent` member offsets, and returns true. The caller performs
the background-scene state transition. This helper prepares the scene;
it does not execute the script or set the event flag. Mark identity is the
list-and-coordinate tuple, not the record index or script identity.

If no new event is prepared, the return is false. The mark survives only
if an eligible nearby marked record was encountered; otherwise all three
words become `WORLD_MAP_EVENT_MARK_NONE`. That cleared-mark sentinel is
separate from the event-list terminator despite their equal value. Loading
or freeing the event-table handle does not clear the mark. The lookup does
not validate the handle, table count, list index, byte offset or terminator.

## Weighted stat bounds and selection

`BuildCumulativeStatWeightBounds` writes one cumulative upper bound per stat
from `STAT_INTUITION` up to, but not including, `STAT_FORTUNE`. A nonzero
raise-clamp delta writes `STAT_WEIGHT_BOUND_NONE` and contributes no weight.
An eligible exact-zero base stat contributes one unit; other eligible base
values contribute `STAT_WEIGHT_BASE_MULTIPLIER` units per point. The native
word total and cumulative stores remain in the first pass. A zero total
returns a null pointer after those writes. Otherwise the second pass scales
each enabled bound into `STAT_WEIGHT_RANGE_SCALE` units and returns the
caller's original array pointer.

`ScaleStatWeight` shares that scale between the cumulative bounds and the
draw. It multiplies a signed dword value, divides by a signed word total with
truncation toward zero, and narrows the result to a word. `RollWeightedStat`
uses one CRT `rand()` draw with the native `RAND_MAX` of 32767, producing an
inclusive 0–10,000 scaled draw. It selects the first signed bound greater
than or equal to the draw. Disabled minus-one bounds are skipped; equality
belongs to the earlier bound. Preserve the integer rounding and inclusive
endpoints rather than treating these as exact normalized probabilities.

The weighted selector returns `RAISABLE_STAT_NONE` when bound construction
fails or the scan finds no covering bound. Its callers test the optional
stat result before applying an increment, as the separate uniform selector's
callers do. This shared output sentinel is distinct from the internal
disabled-bound payload despite both being minus one. Neither belongs in the
closed `CharacterStat` domain. The weighted helper writes shared scratch
storage but does not increment the actor's stats itself.

## Training thresholds and affiliation slots

`TrainingThreshold` uses a piecewise polynomial index: negative native word
levels use zero, levels above `TRAINING_THRESHOLD_LEVEL_CUTOFF` use
`TRAINING_THRESHOLD_HIGH_LEVEL_INDEX`, and all remaining levels use level
minus `TRAINING_THRESHOLD_LEVEL_ORIGIN`. The threshold is three times the
index squared plus seven. Thus level zero yields ten points, negative levels
and level one yield seven, level 99 yields 28,819, and levels above 99 yield
29,410. This is not a clamp of the level or of level minus one. The two equal
99 constants describe different operations within the formula.

`AddTrainingPointsRaw` indexes a counter without validating the group, adds
in native unsigned dword arithmetic, then applies an upper cap computed at
the separately named `TRAINING_POINT_CAP_LEVEL`. Addition wraps before the
cap; the cap is 28,819 rather than the largest threshold returned by the
formula. The checked `AddTrainingPoints` wrapper accepts only the four
battle groups and passes its signed word amount through the native unsigned
dword conversion. Its invalid-group path has no defined C return value.

`ApplyTraining` returns a native word count of level increments. Each valid
group selects its own level word and training counter; an invalid group
returns zero. `RaiseTrainedLevel` compares the next level's unsigned threshold
with the stored counter, including equality, then increments the level word
and the returned count without consuming points. It does not recompute other
stats or impose a separate level cap. The ordinary capped counter stops at
level 99. Raw scripted counters at or above 29,410 can keep this loop true
through level-word wrap; the naming cleanup preserves that unchecked path.

`GetCharacterAffiliation` exposes an unchecked signed-byte lvalue at a slot
index. Slot positions zero, one and two are distinct from the battle-group
values stored there. `RaiseAffiliationLevels` checks those slots separately
in order and skips every negative byte. It forwards any nonnegative byte to
`ApplyTraining`, ignores each returned count, and neither validates nor
normalizes the array. Gaps and repeated groups remain meaningful inputs;
positive out-of-range groups reach the callee's default path. Script writes
can create these states directly, so the storage remains an open signed byte
rather than a closed battle-group enum.

## Shared skill and item hit comparison formula

`RollSkillHit` and `RollItemHit` share the same comparison units, but read
different records and resistance producers. `MAGIC_HIT_STAT_SCALE` scales
record accuracy, target magic evasion and skill/item hit value by 100.
Zero distance uses a 200 accuracy scale; nonfrontal facing multiplies accuracy
by 150 and divides by 100, preserving the existing signed operation order.
These are formula coefficients rather than finite percent inputs.

The scaled hit value plus accuracy is narrowed at `WearSkillValue`'s signed
word input, and its dword return is narrowed again into the local word before
being widened for the comparison formula. That wear helper uses cached skill
wear state even on the item path. It returns one only for a negative computed
result, preserves zero, and caps values above 30000; it is not a lower clamp
to one. Do not widen away either caller boundary or replace its call with a
local stat formula.

The branch compares scaled accuracy against scaled defense **before** applying
resistance. The stronger path adds four times defense to the worn hit value;
the weaker path multiplies the worn hit value by four. Both then pass the
separate `MAGIC_HIT_RESISTANCE_MULTIPLIER` of four to `ScaleActionValue`.
The formula weight and resistance multiplier remain distinct names despite
their equal values. The helper treats every negative resistance as 50 and
computes `resistance * multiplier * value / 100` using native signed dword
products and division; its third argument is not a selector or mode.

The stronger path averages two inclusive zero-through-fourteen offset draws;
the weaker path draws once from zero through fifteen. The final comparison is
strictly greater than defense times the draw, so equality misses. Preserve
all signed word/dword narrowing, unchecked values, random-call order and
early automatic-hit/protection exits. The skill callers use both true and
false `sameSide` values; item callers currently use false. The shared scalar
group introduces no new parameter enum or record identity.

## Screen fade timing and raw modes

`ScreenFadeMode` names the canonical idle, black reveal/cover and white
reveal/cover codes. Its platform parameters, return value and storage remain
signed words. Direction comes from bit zero; white RGB comes from the signed
comparison against `SCREEN_FADE_WHITE_MODE_THRESHOLD`. Neither test validates
the raw mode. In particular, negative odd modes reveal through black, and
zero can update timing and color while leaving the fade idle. The game wait
consumer accepts modes at or below zero as finished, while platform stepping
and blocking completion test equality with zero. Preserve that difference.

`framesPerAlphaStep` counts calls to the fade step, which `RenderFrame` makes
only when DirectX is ready and the application is active. Drawing can be
skipped while this countdown still advances. It is not a wall-clock duration
or a total fade-frame count. Each timer expiry checks the alpha endpoint
before applying `SCREEN_FADE_ALPHA_STEP`; with a positive interval, fifteen
changes reach the endpoint and a sixteenth expiry completes the fade.
Preserve the signed word countdown and unchecked zero/negative interval
behavior. The script direction commands alone enforce their minimum interval.

The game helpers push asynchronous states and return immediately.
`StartScreenFadeAndPushWait` calls the platform starter before pushing its
fade wait; `PushWaitAndStartScreenFade` reverses those operations.
`QueueScreenFadeAndWait` pushes the wait, then a screen-fade request state
whose phase and step hold the raw mode and interval. `RunScreenFadeState`
copies those words, pops the request and attempts the start. Preserve these
orders and the distinct immediate/queued paths, including ignored start
requests. The wait's zero mask/count payloads are unused by its fade branch,
and the native Windows wait pusher never reads its fourth argument.

The alpha endpoints and increment belong to `ScreenFadeAlphaFormula`; the
RGB components and signed mode threshold belong to `ScreenFadeColorSelection`.
Equal alpha and RGB values do not establish one domain. The direction macro's
one is a bit mask, not reuse of the black reveal mode. `SetScreenFadeAlpha`
preserves RGB through the SDK packing macro and evaluates its argument twice;
do not replace it with a single-evaluation helper or add a clamp.

`OpFadeOutAndClear` consumes both script operands even though it discards their
values, requests the fixed clear-command interval, and calls `FinishScreenFade`
even if the request was ignored. Completion pumps frames until the raw mode
is zero, then clears covered state, polls input, clears clicks, resets stored
mouse buttons/coordinates and clears the render target. It does not guarantee
progress while inactive or clear all keyboard state. The command's exact
Hatsudai cell condition for resetting party/text sprites remains a deferred
identity; its purpose does not justify naming it as a new-game location.

## Script bag and gem snapshots

`OpStashBagAndGemItems` uses consecutive script-variable dwords as a snapshot
of the sixteen-entry gem array followed by the sixty-four-entry bag array.
Each packed `ItemStack` and each variable occupies four bytes. The last start
that fits is `SCRIPT_VAR_COUNT - GEM_ITEM_COUNT - BAG_ENTRY_COUNT`, or 176;
the native command applies only that upper bound. Negative indices remain
unchecked. Keep these physical extents separate from unrelated equally sized
records and from counted `ItemStackList` values, which have another layout.

Zero action saves and every nonzero signed word restores. Saving copies gems,
resets their IDs/counts using the current base, copies the bag and then clears
it. Restoring copies both complete arrays without restoring the gem base or
clearing the variable bank. The copy helpers themselves do not clear either
inventory, and their returned pointers are ignored by the command. Preserve
operand evaluation, ordering, full packed bits and unchecked buffer contents.
The script's encoded selector retains `SCRIPT_OP_STASH_ITEM_LISTS`; the handler
name identifies the concrete arrays that selector transfers.

`SaveGemItems` and the save arm of `SaveOrRestoreBag` allocate only for a null
buffer and leave ownership to the caller. The restore helpers accept null as
a no-op. `ResetGemItems` stores the base and changes only packed item IDs and
counts: attachment, detail and attachment-presence bits survive. Returning
from a snapshot does not reinitialize those fields or validate IDs against
the item-record table.

## Battle-stat skill reporting and limits

`ResetBattleStatSkillReport` sets the user's no-effect-picking bit, clears the
reported condition and HP-change word, initializes the global and user result
to `BATTLE_ACTION_MISSED`, and clears the user's result flag. It does not reset
stats or clear `lastChange`, MP-change or target state. The modifying skill
uses it before the hit query; the reset skill uses it before reporting success.

`BattleStatSkillAmountFormula` names the inclusive random percentage endpoints.
Zero additional samples requests one draw; the rounded amount is that draw
times `sqrt(total magic) + valueB`, times
`BATTLE_STAT_SKILL_PERCENT_FACTOR`. Preserve the double multiplication order,
native rounded word and negation selected by the lower flag. The hit query's mode depends on
the resulting signed amount, with zero taking the nonnegative branch.

The effect kind chooses ordered weapon/gun power, accuracy or defense pairs,
magic power/accuracy, magic evasion/defense, or all four magic fields. Returned
word changes are sign-extended and summed. An exact zero sum, including an
unhandled masked kind, reports `BATTLE_ACTION_NO_EFFECT` while retaining the
already-set result flag. It does not test whether any individual field changed.

`BattleStatChangeLimits` names the base multiplier and current-value multiplier
in `ChangeBattleStat`. The first cap clamps a word-narrowed base-times-four
to the battle-stat range. The tentative sum narrows to a word before that cap;
the second comparison uses promoted current-times-two, then narrows on
assignment. The final clamp receives a word and the returned difference is a
word. Preserve this order and all narrowing: raw inputs need not produce a
monotonic increase or decrease. The reset skill separately recalculates derived
stats, copies all twenty-four base words to shown stats and clears fifteen
tally bytes, without a hit query or condition application.

## Held battle input

The fixed input helpers compare `GetPickMode` with
`PARTY_COMMAND_WAIT_MEMBER`: this is the command machine's idle phase, not a
Boolean pick flag. A held joystick mask's comparison with zero separately
tests whether any bits are saved. Preserve that structural mask test and
its distinction from the phase value.

`IsClockAtTickBoundary` observes equality between the remaining frame count
and its reload value. It does not consume a tick or report a stored historical
event. `StepGame` ticks the clock before dispatching the game state; command
entry can then clear the elapsed-tick flag without undoing the counter reload.
Keep these two gates separate, including their behavior on raw clock state.

`CanHoldBattleInput` requires an active battle, idle command phase, view mode
and a hidden command panel, in that short-circuit order. `CanPressPartyPanel`
separately rejects a visible command panel or any visible text plane; it does
not validate a layer slot, mouse state or battle mode.

`ApplyHeldPanelRelease` drops a saved slot if either eligibility predicate
fails, retains it away from the clock boundary, and clears it before calling
the ordinary release with dragging false at the boundary. That delegate can
still reject the click; there is no retry. `ReleaseOrHoldPartyPanel` delegates
dragged, nonbattle and nonview releases immediately. For an in-place battle
release in view mode, it saves the supplied slot only when both the original
press and the current command phase permit it, then tries the held release.
The saved slot can be overwritten; the wrapper neither validates it nor
guarantees that a command panel opens.

The joystick path holds the entire rejected mask, including modifiers, when
a direction is present. On an eligible later pass it substitutes that mask
only if the current stick has no direction, then clears the saved mask before
trying movement. Dragging, lost eligibility or a refused boundary pass also
clears it. Preserve these existing fixed behaviors and input ordering; the
helpers have no original retail identity.

## Compatibility frame timing and message pumping

`CompatFrameTiming` names quantities in the existing compatibility clock:
sixty passes per second, one thousand milliseconds per second, a rounded-up
seventeen-millisecond period, a hundred-millisecond maximum lag and a
one-millisecond timer-resolution request. These are formula units and bounds,
not a closed frame-state domain or reconstructed retail constants.

`WaitForFrameDeadline` requests the timer resolution once, ignoring the
result and preserving the absence of a paired resolution release. It samples
the clock, advances its base by one second when the pass count equals the
rate, and computes a DWORD deadline before converting its difference to LONG.
Only a lead greater than the rounded period or lag greater than the bound
restarts the clock. A positive accepted lead sleeps; equality at either bound
does not restart. Each call then increments the pass count. Preserve integer
division, unsigned wrap, conversion and ordering; do not substitute floating
time, a new clock API or a different catch-up policy. `RenderFrame` calls it
before the vertical-blank wait, including passes that skip drawing.

`PumpMessages` removes and dispatches all pending thread messages. Its zero
minimum and maximum filters mean no message-range filter; they remain SDK
boundary literals with precise fixed-view dispositions. `WM_QUIT` uses the
CRT's `EXIT_SUCCESS`, preserving immediate process exit. An empty queue
returns only while the application is active; otherwise it waits and polls
again, ignoring the wait result. The main loop and nested frame runner share
this helper. Neither helper has a retail identity; their names describe the
existing fixes rather than recovered original spellings.

## Retained text-plane slot

`TEXT_PLANE_RETAINED_SLOT` names allocation slot zero. Ordinary
`CloseTextWindow` hides this slot and returns its index without freeing it;
the no-window sentinel returns unchanged, while other raw indices go to
`FreeTextPlane`. Direct freeing has no equivalent retained-slot exemption.
The constant therefore describes the close lifecycle, not permanent ownership
or a guarantee that the slot always contains a live surface.

Repainting and drawing a cell make this slot visible. Frame waits, scene
clears and showing a layer above the nonparty range hide it; hotspot input
checks its visibility. These operations share the allocation index, not the
equal-valued text-plane kind selector. The creator's kind-zero reuse branch
returns this slot only when its surface already exists, after checking for a
free slot. Its separate surface-descriptor failure still returns numeric zero.
Neither path justifies changing the kind domain or the failure convention.

`InitTextPlaneSlots` marks all thirty-seven slots free, hides them and clears
their two surface pointers. It leaves other fields untouched and performs no
release; invoking it on live records can discard surface references. Its
declaration belongs beside the plane type, as does `FreeTextPlane`.

Initialization marks the plane slots before requesting kind zero and
stores the returned index in `g_infoPlane`. The ordinary successful allocation
then uses the first slot, but the unchecked failure path does not establish
that this global always equals zero.

`FreeTextPlane` takes an unchecked unsigned word index. A null frame surface
returns `TEXT_PLANE_NONE` without clearing any other state or releasing a
remaining glyph surface or text allocation. Otherwise it deletes all twenty
text and attribute rows with the observed scalar-delete referent, frees both
row-pointer arrays through `FreeBlock`, releases the two nonnull COM surfaces
and zeros the entire record before marking it free and hidden. Both paths
return the no-plane sentinel. It does not traverse `menuLines`; full-record
clearing discards that pointer. Graphics teardown applies this operation to
every slot, including the retained slot. Preserve these release boundaries,
unchecked inputs and native allocation/deallocation conventions. Creation,
hotspot routing and broader menu ownership remain separate reviews.

## Camera translation steps

`SlideForwardStep`, `SlideBackStep`, `SlideLeftStep` and `SlideRightStep` are
one-frame callbacks, selected by the move state's low nibble. Each increments
the supplied progress by `CAMERA_SLIDE_UNITS_PER_FRAME`. A strict comparison
with `CAMERA_SLIDE_CELL_UNITS` selects completion: equality still uses the
normal displacement. Completion instead uses `CAMERA_SLIDE_REBASE_UNITS`,
commits the party step and rebuilds room geometry before translating both
camera endpoints. Progress is not reset or clamped by a slide callback.

Starting at zero, eight forty-unit increments reach the cell boundary and
the ninth completes it, replacing that frame's displacement with minus one
cell. Preserve the float literals, native x87 comparison/store behavior,
operation order and strict boundary. These are camera/world units rather than
map-cell indices, milliseconds or a variable based on elapsed time. The cell
distance agrees with geometry's integer `CELL_SIZE`; the slide constants
retain their separate floating representation and compiler-generated pool
identities. The positive displacement and negative rebase pool slots have no
native referrers, so their existing last-resort data pins remain necessary.

For north/east/south/west respectively, forward uses positive z, positive x,
negative z and negative x; back reverses those signs. Left uses negative x,
positive z, positive x and negative z; right reverses them. Both endpoints
move together and y stays unchanged. An unhandled raw view direction makes
no endpoint change while retaining progress, completion and commit behavior.
The return value means this callback completed; the animation dispatcher
separately reports whether it ran a move and owns later state/reset/redraw work.

## Script context allocation and cleanup

`AllocScriptContext` allocates one zero-filled context, stores the raw signed
mode word and borrowed actor pointer, and clears its frame-stack handle,
code handle and position. It neither makes the context current nor starts a
script. Allocation failure is not checked before the stores. The mode word
has zero, one and raw scene-index producers; no current source consumer
establishes a finite domain, so keep its identity unresolved rather than
introducing an ordinary/actor enum.

`SetCurrentScript` only swaps the global pointer and returns its previous
value. `StartScript` and `StartScriptInCode` make the supplied context current
before delegating to file-entry resolution or the supplied code's entry table.
They ignore the replaced context and do not allocate, free or unwind it.
The code-entry variant also passes the supplied argument and entry as the two
script call arguments. Preserve raw word narrowing and unchecked entries.

`EndScript` discards the supplied context's call frames and closes the shared
script-window stack. It does not clear that context's code/position, free the
context, release cached code or change the current pointer. `ClearScriptPosition`
is the separate two-store helper used during allocation and a normal return
with no remaining call frame. `FreeScriptContext` runs the cleanup and frees
the context, returning null without clearing the current pointer. Its argument
is not null-safe because cleanup dereferences it first.

Scene cleanup explicitly stores the returned null into the current pointer;
the message hook restores its saved pointer after freeing the nested context.
Other callers preserve their existing behavior, including `RunScript` ending
without freeing its allocated context. These ownership differences are part
of the native contract, not fixes to apply during naming cleanup.

## Script file cache

`AppendScriptFileToCache` always allocates and links a new cache entry before
loading its block. It does not search for duplicates or inherit the existing
entries' hold counts. Allocation and load failures retain their unchecked
native boundaries. `ScriptFileListTail` requires a non-null list head.

`FindCachedScriptEntry` searches by the block's current ID and returns the first
match's code handle and entry-table offset; a miss returns both fields zero.
`LoadScriptFileAsCachedId` searches that same ID, reloads the first matching
block or appends a new one, then overwrites the loaded block's ID with the
requested cache ID. Disk file identity and cache identity are separate words.
It neither clears all previous entries nor guarantees unique IDs.

`OpLoadScriptFileAsCachedId` reads the cache ID first and masks it to a byte,
then reads the signed source-file word. It consumes both operands before
rejecting actor-file IDs. The shop portrait and diagnostic branches select
by source file, with the cache-ID guard; they do not select a script entry.
The opcode's serialized value remains 624. Dispatch continues the script
after this operation; it does not jump into the loaded block.

`PreloadScriptFiles` appends the eight bank files and five system files in
their native order. `SCRIPT_CACHE_RESIDENT_TAIL_ID` identifies the last
preloaded file and the equality boundary used by `TrimScriptFileCache`.
It names a cache-lifetime role, not that script file's unrecovered gameplay
purpose. Other uses of the same script ID need their own contract review.

`HoldScriptFiles` increments each currently cached entry's signed word.
`ReleaseScriptFiles` decrements positive counts and clears nonpositive counts;
it frees nothing. Preserve the native word wrap and signed comparisons.
Trimming finds the first resident boundary, then advances through the
contiguous nonzero-held run only while the current boundary is held. It
detaches and frees the entire remaining suffix, including any later held
entry beyond a zero-held entry. Missing boundaries, null blocks during the
boundary search, or a held run reaching the list end cause an early return.
These rules do not implement an independent reference-count check per file.

## Script character classification

`ReadCodeChar` reads an unsigned byte and consults the CRT lead-byte table.
A lead consumes a second byte and packs the first byte into the high half of
the returned word. It does not validate the trail byte or check a block's
length. A missing code handle returns zero without advancing the position.

Retail `StepScript` calls `_ismbcprint` on the unsigned character word.
The compatibility helper `IsScriptTextChar` preserves that query for single
bytes; for larger words it checks only the low byte against
`SCRIPT_TEXT_TRAIL_BYTE_MIN` through `SCRIPT_TEXT_TRAIL_BYTE_MAX`, excluding
`SCRIPT_TEXT_TRAIL_BYTE_EXCLUDED`. `SCRIPT_TEXT_SINGLE_BYTE_MAX` separates
the two branches; `SCRIPT_TEXT_TRAIL_BYTE_MASK` extracts the tested byte.
Their equal numeric values describe different operations. These are bounds
and masks, not an enum of allowed characters or script opcodes. In particular,
the compatibility helper does not validate the high byte or prove that a
character exists in a font. Preserve the fixed path's current behavior.

Nontext words go to opcode dispatch. Text is first offered to capture; a
captured character returns numeric zero without writing a window or advancing
text delay. Otherwise window output supplies the signed word result, and
delay advances unless that result is `SCRIPT_END`, including for a deferred
character. `StepNextScriptChar` evaluates its window expression twice and
keeps the existing function-argument evaluation order unspecified.

## Menu equipment requirements and prices

`LacksItemRequiredStats` compares total vitality plus `statBonus` against the
record's vitality requirement, then checks dexterity only if the first test
passes. Equality meets a requirement. Both menu callers supply positive
displayed gun level for their positive-level gun branch and
`ITEM_REQUIREMENT_NO_STAT_BONUS` otherwise. The zero is an additive identity,
not an equipment selector or a false result. Keep repeated expression
evaluation and short-circuit order. This predicate does not include group
eligibility or curses; those decisions remain caller-owned.

`FormatItemMenuEntry` writes the shared scratch line and returns a scaled
unit price. Its markers distinguish eligible group/accessory handling from
stat deficiency; it does not equip an item or disable a menu row. The
equipment callback separately marks curse failures red/disabled and stat
failures yellow/disabled, while passing rows are white/normal. Preserve the
shared-record reloads around helper calls and the existing member guards.

`ScaleItemPrice` computes signed dword `numerator * price / denominator`,
then multiplies by the sign-extended word quantity. `GetItemMenuTotal` sums
that result per packed entry. Division therefore truncates each unit price
before quantity: price three at a one-half ratio for quantity two returns
two, not three. Preserve native multiplication widths, signed division and
accumulation without widening or saturation. Zero price or quantity does not
bypass division, and an invalid denominator has no error-handling branch.

## Item hit and action-result boundaries

`RollItemHit` computes resistance and the hit decision; it does not compute
damage or inflict a condition. Its result and `sameSide` input use the native
word-sized Boolean transport, independently of the signed resistance and
`BattleActionResult` protocols. Both callers pass false for `sameSide`.
The condition-only item path uses a positive hit result before calling
`InflictCondition`; the damaging path delegates to `RunItemAttack`.
Protection records `ATTACK_RESIST_PROTECTED` and returns false. After writing
success, resistance at or below `ATTACK_RESIST_REFLECT` returns true without
a random hit roll. Equipment scaling preserves these nonpositive codes;
half-reflection also passes the ordered threshold, while protection exits
earlier. Preserve the ordered comparison rather than testing only one value.

`ComputeItemDamage` accepts the same Boolean hit. A false input returns zero
before reading records or stats. Its existing floating-point formula, signed
word power conversions and final damage helpers remain unchanged; this pass
does not treat its remaining scalar coefficients as hit/result codes.

`RunItemAttack` trains magic on a hit, computes damage and changes a hit with
zero damage to `BATTLE_ACTION_MISSED` plus false. This deliberately overwrites
the damage helper's no-effect result. It then copies the Boolean into the
attacker's one-bit result flag and the action result into the signed result
field before applying the resistance outcome. It ignores that outcome's
return value, then returns `RollItemCondition`'s result. That return reports
the condition-roll path reaching its infliction call, not whether the attack
hit or dealt damage, and the sole item-use caller discards it. Preserve the
global-result snapshot order, native fields and all existing early exits.

## Bag capacities and the standard stack limit

`BAG_ENTRY_COUNT` covers the 64-entry physical bag. Its first
`BAG_ORDINARY_ENTRY_COUNT` entries (48) and final `BAG_SCENARIO_ENTRY_COUNT`
entries (16) are separate allocation/search ranges. The fixed compaction
temporary can hold one scenario stack per physical bag entry, then returns
those stacks to empty scenario entries before using empty ordinary entries.
The retail temporary holds only sixteen stacks; additional scenario stacks
are cleared rather than retained. The fixed scenario insertion fallback scans
only the ordinary range after the existing scenario-range insertion. These
fixed bounds reuse the bag capacities without changing either algorithm.

`ITEM_POOL_SIZE` also evaluates to 64, but bounds separate packed pool storage
and its own readers/writers. It is not an alias for bag capacity. The pool's
unresolved larger gameplay purpose remains independent of its proved extent.
`ITEM_STACK_STANDARD_LIMIT` is 99: selected item kinds return it from
`GetItemStackLimit`, pool insertion uses it when topping up matching entries,
and the shop quantity selector uses it as a limit. It is not the packed count
field's representable maximum or an invariant enforced on every store.
`AddToPool` writes the remaining signed quantity into the first empty entry's
eight-bit count without capping it at 99, and drops a remainder when no empty
entry exists. Preserve that truncation, unchecked item input, metadata behavior
and absence of an overflow result. Weapon, gun and armor kinds return a
separate one-item limit; unknown kinds also default to one.

The fixed discard menu's empty-page message uses `TEXT_ATTR_DEFAULT` and
`MENU_LINE_DISABLED`, like its existing title. Its zero `itemCount` test is
an empty collection check. Retail has no such message or empty-menu exit;
the fixed menu enables cancellation and returns false when there is nothing
to discard. The caller stops retrying insertion on that false result.

## Weapon and gun hit comparison scales

`RollWeaponHit` and `RollGunHit` return a native Boolean while storing a
separate `BattleActionResult` in the attacker and action global. Blocking
conditions on the target or a behind-facing relationship immediately succeed
without drawing a random value. Their resistance parameter is unused; neither
helper applies resistance or spends ammunition.

Both use signed shown accuracy/evasion, with the existing blind adjustment
applied only to accuracy. Gun evasion alone is doubled for a dancing target;
`GUN_HIT_DANCE_EVASION_MULTIPLIER` is separate from the equal-valued distance
multiplier. A negative `GetAttackRangeExcess` means distance minus attack range
is negative. This **below-range** path multiplies accuracy by
`PHYSICAL_HIT_BELOW_RANGE_ACCURACY_SCALE` (50); the other path uses
`PHYSICAL_HIT_STAT_SCALE` (100). Preserve that direction of the comparison.
Zero distance doubles attack. Nonfrontal facing scales evasion by 75 instead
of 100; these factors establish comparison units, not bounded percentages or
new parameter types.

The full-hit test selects its random distribution before multiplying attack
by `PHYSICAL_HIT_ROLL_ATTACK_MULTIPLIER` (8). Attack at least defense uses the
mean of two draws from minus 2 through 12; lower attack uses one draw from
zero through 15. `RandomAverage` divides the nonnegative offset sum before
adding the lower bound: offsets zero and one in the two-draw path yield minus
two, rather than truncating the mean of minus two and minus one toward zero.
This is not a uniform draw from the same endpoints. A failed full-hit test keeps
the multiplied attack for the subsequent defense-times-zero-through-seven
graze test. Success and graze both return true, while a miss returns false.
Keep the signed `i32` products, greater-or-equal comparisons, native random
call order and zero/negative evasion behavior without clamping or probability
normalization. The respective resolver consumes the Boolean separately from
the stored action result.

## Gun round distribution and cached power

`PrepareGunRoundDistribution` obtains the gun's available burst rounds. A
result below one returns zero before changing the distribution caches. Otherwise
it prepares the dexterity/vitality requirement penalties and gun/ammunition
power, clamps the requested target count using the gun's packed limits, and
distributes rounds into a cached prefix. The clamp can increase a requested
count to the gun's minimum, so this operation does not filter a target list.
Its caller uses the returned prefix length as the target-list count. Native
party ammunition quantities remain signed words; field actors use the existing
255-round supply before applying the gun's byte burst limit.

`GetGunRoundPercent` interprets the loaded raw handle as byte rows with stride
`GUN_BURST_MAX_TARGETS`. Its `table + count`, followed by row index minus one,
selects row `count - 1`; the second index is unchecked. The normal count clamp
is one through fifteen. That access pattern does not establish the raw file's
whole extent, validate its bytes, or prove that any row sums to 100.

`DistributeGunRounds` clears both sixteen-word caches, then resolves the raw
handle even when the requested count is nonpositive. For each requested entry,
it tests the signed `i32` rounds-times-percentage-byte product for zero and
stops when that product is zero or fewer than `GUN_ROUND_MIN_SHARE` rounds
remain. It computes the product again into an `i16` share **before** dividing
by `GUN_ROUND_PERCENT_BASE`, floors the share to one and caps it at the remaining
rounds. It stores that share and its computed power, subtracts the share, and
returns the filled prefix length. A zero-weight entry stops the whole loop;
the function does not redistribute leftovers. For example, 1000 rounds at a
percentage byte of 100 produce a nonzero wide product, but the word share
becomes minus 31072 before division and is subsequently floored to one.

Each requirement penalty floors the divisor to `GUN_REQUIREMENT_MIN`, computes
`GUN_REQUIREMENT_PENALTY_BASE - stat / requirement`, narrows that expression at
`ClampShort`'s input and clamps between `GUN_REQUIREMENT_PENALTY_MIN` and the
CRT's `SHRT_MAX`. The two cached penalties come from total dexterity and vitality
with their corresponding item requirements. They are power losses, separate
from target counts, round shares and the equal-valued minimum-power constant.

`ComputeGunBurstPower` starts from the ammunition power without flooring it,
adds each round's power, then subtracts the combined native word penalties and
floors the decayed word to `GUN_BURST_POWER_MIN`. It adds gun base power once
after the loop. Preserve word wrapping, the unfloored first round and base-only
result for nonpositive round counts. `GetGunAttackPower` accepts any nonzero
cached head power, including negative values, and otherwise uses the shown gun
stat. `SpendGunRounds` charges only party-side ammunition, but always shifts
both caches and clears their extra tail slot. `SpendAllGunRounds` skips a null
actor and otherwise repeats while the current round count is nonzero.

## Skill-attack hit and result storage

`ResolveSkillAttack` forwards weapon/gun modes to their respective resolvers;
their mode argument remains a native word. Other modes roll the skill hit,
award hit training before computing damage, then turn a hit with zero computed
damage into `BATTLE_ACTION_MISSED` and `false`. This overwrites a preceding
`BATTLE_ACTION_NO_EFFECT` from the damage helper. Preserve that native outcome,
the separate result-code and Boolean stores, and the attacker snapshot into
its one-bit hit and signed seven-bit result fields before resistance processing.
The final return is the condition-roll result;
the sole attack-skill caller discards it. It does not report overall attack
success, hit status or damage amount. The later resistance/condition calls and
their global side effects remain in their original order.

## Character level ceiling and fusion levels

`CapCharacterLevel` in [Stats.h](../include/Game/Stats.h) applies only the
upper ceiling `CHARACTER_LEVEL_MAX=99`. Its native signed word input and
signed `i32` result preserve zero and negative values. It does not establish
a lower bound or validate every stored character level.

[Fusion.h](../include/Game/Fusion.h)'s `GetFusionSlotDemonLevel` obtains the
roster ID and reads its original demon-table level. Current character levels
are separate. Pair/triple base formulas average those table levels and add
five; the growth formula instead averages current levels minus table levels.
Keep their native word intermediates, signed truncation and cap-before-byte
conversion. For example, a growth quotient of minus one passes through the
upper-only cap unchanged and becomes 255 when converted to the returned byte.
Adding a zero floor or moving the cap after that conversion changes retail
behavior. Missing roster IDs remain unchecked before the table access.

## Party pool change units

`DamageParty` and `HealParty` accept a native `i16 amountOrPercent`. A
negative input encodes a flat point amount; a nonnegative input encodes a
percentage of maximum HP. `ComputePoolMaxPercentAmount` uses the unsigned
maximum word, signed promoted multiplication/division and a minimum change
amount of one. Its result stays `i32` without the battle-stat clamp's word
conversion. Zero-percent and zero-maximum inputs still calculate one point.
The scale constants in [CharacterPools.h](../include/Game/CharacterPools.h)
do not establish a minimum current HP or a finite percent input domain.

Both party helpers count eligible processed members, even when saturation
prevents an HP change. They call `ApplyEmptyPools` after each processed member;
damage alone supports Newton exclusion. Preserve the actor reward caller's
native ID-word argument to `HealParty`: the function interprets that word
through this amount/percent protocol, without a replacement reward value.

## Object record equipment and mirroring

[ObjectRecord.h](../include/Game/ObjectRecord.h) stores eight native signed
item-ID words in the same `EquipSlotIndex` order as the destination equipment.
`equipmentItems` uses `ItemId` with the native `i16` storage annotation and
`EQUIP_SLOT_COUNT` extent; the serialized stat byte array uses `STAT_COUNT`.
Keep the distinction between source item IDs and destination packed
`ItemSlot` records. Initialization preserves the original eleven-bit item
narrowing, independent attachment reset, gun/ammunition branches and quantity
normalization. The serialized record layout stays unchanged.

`CopyFirstCharacterIntoObject` uses the base pointer from `GetCharacters`,
not a party or roster lookup. It copies selected metadata and the stat block,
then recomputes stats using the object's equipment and fills its pools from
that first stored character's maxima. It does not clone the character's ID,
name, equipment, skills or current pool values. First storage position does
not imply current party-leader identity. The raw record-state byte and
uninterpreted serialized spans retain their explicit identity deferrals.

## Cached skill wear

`CacheSkill` copies the selected skill header, caches its A/B parameter bytes
in word slots, stores the supplied word record value as both base and current
value, and starts the word use counter at one. The battle animation callers
supply shown magic accuracy as that value. Resetting the record cache marks
its ID absent and restores current value from base; it does not clear the
header, A/B values or use counter.

`RollCachedSkillWearPercent` narrows use-count times cached wear to a signed
word, calls `RandomPercent` with offsets minus twenty through twenty, narrows
the return to a signed word and caps it only from above at one hundred.
Negative percentages remain possible. Its scale and cap are separate roles
despite both being one hundred; the random helper's signed rounding remains
unchanged.

`AdvanceCachedSkillWear` returns immediately for an absent cached ID.
Otherwise it rolls once, computes three discarded quotients from cached A,
B and base value, and advances the word use counter. Each product narrows to
a signed word before division by one hundred. The three volatile local stores
follow the existing exact-body rule exception; none replaces the cached
values. The skill branch calls it after `ApplySkillEffect` independently of
hit success. Native word wraparound remains intact.

`WearSkillValue` has no absent-ID guard and does not advance the counter.
It uses the same cached wear even for item callers, but multiplies the supplied
signed word into a dword and divides before any result substitution. Only
negative results become one; zero stays zero, and values above thirty thousand
are capped. This is not a clamp to the inclusive range one through thirty
thousand. Keep these bounds separate from the initial use count and from the
discarded quotients' word arithmetic. The source export preserves both
arithmetic boundaries and all scalar values in retail and fixed builds.

## Condition infliction rolls

The weapon, gun, skill and item condition rolls share a fortune draw from zero
through twenty, a power multiplier of ten and a separate resistance multiplier
of two. Weapon/gun defense draws span zero through forty; skill/item defense
draws span zero through thirty. Each `RandomAverage` call requests zero
additional samples and therefore consumes one draw. These are formula bounds
and coefficients, not attack modes or closed parameter domains.

All four clear the reported condition first. They reject an absent supplied
code, damage below `target->level / 2 + 1`, and action results at or beyond
reflection. The target's level is an unsigned byte; the threshold is a dword
numerical amount, with equality sufficient to pass. Fortune plus its roll
narrows to a signed word before comparison. Defense times its roll also narrows
to a signed word before subtraction from the scaled dword power. Both later
comparisons require strictly positive differences; no probability or overflow
normalization is performed.

Skill/item rolls use their record hit value plus the cached record value,
narrow through `WearSkillValue` and retain its returned low word. They use
weapon defense rather than magic defense. Gun rolls use gun power/defense;
weapon rolls use weapon power/defense and apply the existing dance and berserk
power boosts in dword arithmetic. Keep these stat and width differences even
where the scalar coefficients are shared.

Weapon restrictions depend on any nonzero native mode word. The other three
check the supplied condition against the restricted list only for a nonnegative
global target ID while field mode is active. Nonnegative IDs are field targets;
zero is a valid field ID, not an absent handle. The weapon/gun rolls use the
supplied condition in these early gates, but use `g_attackCondition` for the
later resistance check, reported condition and infliction call. Skill/item
rolls keep using the supplied code. Their current callers pass the global or
record code respectively; do not erase the parameter/global distinction.

A true return means the helper reached its `InflictCondition` call. The
resistance helper and infliction helper resolve a composite inflict code
independently, potentially drawing again and choosing different conditions.
The void infliction helper need not add a new condition. Neither the return nor
the reported inflict code proves overall attack success or a newly applied
condition. Existing caller ordering, ignored return paths and separate hit,
damage and resistance-result protocols remain intact in both source builds.

## Floating damage factors

The four damage paths keep their original double literals through named macro
expansions. `MAGIC_DAMAGE_BELOW_DEFENSE_FACTOR` is the skill/item-only 0.8
factor applied before square-root subtraction when worn signed-word power is
below magic defense. Common factors separately identify pick-blocking 1.2,
zero-distance 1.5, and the 100.0 scale passed into `RoundToInt`. The facing
macro has independent behind 1.5 and other-nonfront 1.2 factors. These roles
can compound; equal values do not make them the same gameplay quantity or
prove that physically distinct compiler literal data should be merged.
Macros preserve literal precision without adding named static storage.

Skill/item damage retains native word narrowing on both sides of
`WearSkillValue`, signed magic defense, and the existing unguarded square root
for negative defense. A zero defense skips division rather than rejecting the
attack. Weapon/gun damage retains its separate floored radicand, power/defense
ratio and critical/graze adjustments. Weapon power boosts affect the numerator,
while its ratio-branch comparison reads unboosted power again. Neither the
shared factors nor their names unify these algorithms or result-word inputs.

Only skill damage has element-guard halving: any nonzero guard count divides
the rounded hundredfold dword amount by `SKILL_ELEMENT_GUARD_DAMAGE_DIVISOR`
once, with signed truncation toward zero. It precedes the integer resistance,
moon and random-percentage stages and their final division/clamp. Additional
guards do not repeatedly halve damage. Item damage has no such stage.

The helpers return a damage amount independently of hit/action results. A
false skill/item hit, or exact zero weapon/gun result word, returns zero before
record/stat reads. After finalization, skill/item/gun test exact zero for
no-effect; weapon preserves its nonpositive test. Skill/item resolvers can
subsequently overwrite hit-with-zero as missed. Keep rounding, signed overflow,
all floating spills and queries, and those later caller decisions unchanged
in both generated source modes.

### Physical damage coefficients

Weapon and gun damage share a 0.2 defense weight in the radicand, additive
ratio offsets 2.2 and 1.0, and a 0.25 graze factor. Private literal macros
name these roles without changing double precision or adding storage. The
compiler subtracts the stored negative ratio offsets to implement the positive
additions; source names do not redefine those data referents.

The stronger-ratio branch includes equality. Gun compares its cached signed
power against defense; weapon compares unboosted shown power even though
dance/berserk boosts affect its floating numerator. A zero defense skips ratio
division. Only a negative radicand is replaced by double zero before square
root; this floor does not normalize the ratio or intermediate damage.

Exact critical result adds the unsigned-byte level plus
`PHYSICAL_CRITICAL_LEVEL_OFFSET` before the common modifiers. Exact graze
result applies its quarter factor after facing and before proximity. Other
nonzero result words remain open inputs. Retained zeros distinguish the early
amount return, floating radicand comparison/store, grid-distance equality and
final damage test; none is justified as generic handle validity.

## Physical resolver result protocols

`EXCEPTIONAL_ATTACK_NONE` is the zero return that requests an ordinary hit
roll. It is separate from the zero-valued stored missed action code and the
later Boolean hit-false test. Exceptional rollers can store missed and still
return the fallback. The resolvers compare their raw signed result against
`BATTLE_ACTION_LETHAL`, then handle that exact lethal code separately; they do
not convert the local result word into a finite enum or overall success flag.

Lethal damage assigns the fixed dword `PHYSICAL_LETHAL_DAMAGE_AMOUNT` of
32,767, bypassing the floating damage helper. It neither reads target HP nor
clamps a previously computed amount. Both resolvers request one training point
for a nonzero exceptional result and another on the lethal branch. The
training helper's cap can prevent either request from increasing its stored
total. Ordinary hit training remains conditional on the hit helper's result.

Native mode zero permits the exceptional lethal comparison; any nonzero mode
skips it while retaining critical rolling. Weapon condition rolling also uses
nonzero mode to enable its field-restricted condition gate. Gun condition
rolling instead consults global target sign and field mode independently.
Callers supply raw zero for party targets and `IsFieldModeAtLeast(false)` for
nonnegative field targets. Preserve the word ABI and these distinct consumers.

Ordinary damage consumes the actor's stored result separately from the local
hit/exceptional result and its one-bit flag. Resistance followup can replace
target/self changes and action results after either damage branch. Both
resolvers finally return the condition-roll outcome. Combat dispatch ignores
that return and spends gun rounds afterward; delegated skill resolution
forwards it. The return does not promise a successful complete attack.

## Exceptional attack roll scales

Both physical exceptional rollers use the same named scalar formula. Square
the existing moon weight and divide by four before comparing strictly against
the inclusive zero-through-255 draw. The draw occurs before immune/protected
resistance checks; either resistance blocks further rolling without restoring
the consumed draw. The weight spans one through fourteen, so its integer gate
threshold spans zero through forty-nine. A zero threshold cannot pass.

When mode is zero, scale the attacker's half-intuition-plus-fortune score by
the inclusive 80..120 draw and double 0.01, then add the signed equipment
modifier before rounding. Scale the target score by the separate 100..200 draw
and 0.01 before rounding. Both request zero additional samples. Only a strict
attacker advantage selects lethal; equality continues to the critical test.
Nonzero mode skips these two draws, not the outer gate or the critical test.

Critical rolling adds independent inclusive 0..7 and 0..31 draws to attacker
and target protection-plus-intuition sums. Add the same modifier only to the
attacker comparison; require strict superiority. On failure store missed and
return the separate exceptional fallback. On a blocked outer gate return that
fallback without changing the stored result. These are numerical scales and
draw bounds, not percentages already normalized by the RNG or finite result
parameter types. Preserve floating precision, signed native transports, draw
order, modulo behavior, globals and the two distinct retail function copies.

## Script block layout and record encoding

`ScriptCodeLayout` names byte quantities: 256 four-byte `ScriptRange` records
occupy 1,024 bytes. A fresh code handle adds one zero byte for each entry,
for 1,280 bytes total. The single-byte tail declaration describes variable
payload storage. These quantities do not identify unrelated scratch buffers
with the same size. `GetScriptEntryOffset` returns the table's word offset,
transported as a signed word; it does not advance the script position.

`ScriptEntryEncoding` describes the encrypted record reader. The ordinary
header contains an entry byte and length word. Length 65535 introduces two
flag bytes and a replacement length word, making a seven-byte header. It is
a conditional-record marker, not an absent entry or EOF. When the condition
predicate chooses a skip, `SkipBytes` reads raw bytes without advancing the
crypt key. The block reader's encrypted count drives iteration; its size
subtractions do not enforce payload bounds or detect read failures.

The resizer replaces exactly zero signed length with one. It preserves
negative transport and word narrowing at the move boundary. Shrinking moves
the tail before resizing the handle; growing resizes first. The tail mover
updates the current length and later offsets only when trailing bytes exist.
A zero tail leaves that metadata unchanged. The cleanup retains these native
boundaries rather than adding validation or changing record semantics.

Block IDs remain mutable signed words. Disk loading assigns a file ID, cache
loading may replace it with a lookup ID, and layer/object loaders assign their
own identities. `SCRIPT_BLOCK_OBJECT` selects the object-script path;
`SCRIPT_ENTRY_COUNT` describes the table extent. Neither establishes a closed
domain for all block IDs or entry parameters.

## Word-list ownership and roster skill prefix

`RecreateWordList` frees the old array and allocates a cleared replacement;
it does not preserve entries. Initialization stores the requested signed word
count even when it is nonpositive, in which case the array is null. Freeing
clears the count and releases a nonnull array. These functions require a valid
list pointer and retain the allocator's unchecked failure behavior.

`AppendUniqueSkill` rejects a null list or an existing equal word, otherwise
copies through the shared scratch array, increments the signed word count,
recreates the allocation, restores the old words and appends the supplied
word. Its result is the new count, not the appended index or a Boolean.
It validates neither the skill ID nor the learning capacity. `RemoveWord`
removes the first match, stably shifts it to the end and recreates the shorter
array; it returns the remaining count. `WordListScratchExtent` names the
existing sixty-four-word scratch storage, not an enforced input limit.

`RosterSkillPrefix` names the six-word prefix retained by
`TrimSkillListPrefix` on non-human roster admission. Only a list longer than
that prefix is reallocated and then stripped of zero words; shorter lists,
including their zero words, remain unchanged. Null or already-short lists
return minus one. Successful trimming returns the count after zero removal,
which can be less than six. This rule does not establish a universal skill
capacity or share the thirty-skill learning threshold's identity.

`WORD_NONE` reports an absent search/removal or rejected append;
`WORD_LAST` selects the final destination in `MoveWord`. Their equal minus-one
values have distinct roles. Movement reads the source before resolving the
last-slot selector and retains unchecked signed indices and stable shifting.
The access helpers preserve raw signed word storage rather than retyping all
words or indices as skill identities.

## Skill table headers, cached headers and use-mode results

`LoadSkillTables` loads the encrypted skill table into a handle, snapshots its
signed record count for searches, then loads the raw per-area flags into a
separate allocation. It closes each stream in that order, without checking
open/read failures or releasing previous allocations on repeated loading.
`GetSkillCount` rereads the live table count rather than that search snapshot.

`GetSkillTableHeader` always selects table storage. A negative or out-of-range
signed ID reacquires the handle pointer and selects Agi, without validating
that fallback index or the stored offset. `GetSkillHeader` first selects the
cached twenty-byte header only for a matching nonnegative cached ID; all
other requests go through the table getter. It neither loads nor populates
the cache. Returned pointers borrow their respective storage.

Names and descriptions always come from the table record's tail after its
twenty-byte header, even when parameters are cached. The description follows
the first null-terminated string. No terminator or payload-bound check is
added. `CopySkillHeader` copies exactly the header, optionally allocating its
destination; it does not copy either string. The message selector keeps its
native word Boolean: zero selects before-message, any nonzero value selects
after-message. The cost accessor sign-extends the stored signed byte.

`SkillUseModes` is a bit set stored in a byte and transported to the checker
as an unsigned word. `CheckSkillUseModes` checks field-battle permission first,
then field and world-map permission through separate mode queries. Composite
bits and concurrent mode flags retain this ordered short-circuit behavior;
unrecognized bits do not independently grant permission. The result domain
`SkillUseModeResult` contains allowed one and forbidden minus one, with no
zero result. Consumers compare these codes rather than treating both nonzero
values as C Boolean truth. This check is separate from area restrictions and
resource affordability.

`FindSkill` searches inclusively from a signed word ID up to the separately
loaded count snapshot. Its three `SkillFamily` selectors retain unsigned word
transport; a record with family `NONE` never matches, even when a selector is
zero. The byte level is compared against a signed word ceiling. A negative
ceiling therefore rejects every record. The first match returns the current
signed ID, and exhaustion returns `SKILL_ID_NONE`. Negative starting IDs remain
unchecked and use the header getter's Agi fallback during the search; no clamp
or selector validation is added. The skill-rank builder passes the character's
three affiliations and level in both its counting and filling passes.

## Skill affordability and composed availability

`GetSkillCostMargin` evaluates the signed cost without spending anything.
Negative costs select HP; nonnegative costs, including zero, select MP. An
empty selected pool returns minus one before checking whole-pool codes. For
a nonempty pool, whole-HP and whole-MP codes return zero. Ordinary HP returns
current HP minus the negated cost minus one, reserving one point; ordinary MP
returns current MP minus cost. The result is an affordability margin rather
than the pool value that payment would leave. Native signed word loads and
result truncation remain unchanged, and arbitrary word costs are not validated.
`CannotPaySkill` tests this margin for negativity and returns a native dword
Boolean. Actual payment remains the separate `PaySkillCost` operation.

`CheckSkillArea` grants all skills except Traesto, Traport and Trafuri without
reading area flags. For those three, any nonzero field marker returns zero
first. Otherwise `AREA_SKILL_TRAVEL_ALLOWED` selects bit zero in the current
area's byte and maps it to allowed one or forbidden minus one. Other flag bits
are ignored; the area index and allocation remain unchecked.

`CheckSkillAvailability` checks mode permission first, then cost margin,
then forwards the area verdict. Its separate `SkillAvailability` domain keeps
the composed meanings explicit: minus one forbids use by mode or area, zero
blocks use through affordability or the field marker, and one allows use.
Zero does not uniquely identify a resource failure. The numeric forwarding
from `SkillAreaAvailability` is intentional at this native word boundary.
Consumers require a positive/allowed result; neither negative nor zero means
usable. The MAGIC and EXTRA command formatters retain calls whose results
the original code discards.

`CountUsableMemberSkills` retains a word Boolean `checkCostAndArea`: any nonzero
value uses the composed check, while zero checks only mode permission through
the shared skill view. It counts matching list entries rather than unique
skills, performs no payment, and does not include the separate condition or
character-lock checks. The party picker requests the composed check.

## Shared skill view and field accessors

`GetSkillView` overwrites one shared twenty-six-byte view on every call and
returns a borrowed pointer to it. Its name and description point into separate
shared buffers, each sized by `SKILL_VIEW_TEXT_CAPACITY`. These are the retained
256-byte storage extents, not enforced string-length limits: both copies use
unbounded `strcpy`. A later call overwrites the view and both strings.

The native initial copy spans all twenty-six bytes, including the pointer
slots that are then overwritten. Preserve that copy even when its effective
source is the twenty-byte cached header. Parameters come from the effective
cached-or-table header; text is independently selected from the table tail.
The operation neither creates an owned view nor changes which skill is cached.

The separate accessors also read the effective header. `GetSkillKind` returns
the low six bits as a native dword, `GetSkillMode` returns the high two bits as
a word, and family/level getters zero-extend their stored bytes to words.
Known enum names do not add validation: unknown stored values remain
unchanged. These getters do not populate the cache, mutate records, or require
the shared menu view.

## Field-effect skill handlers

`UseFieldTravelSkill` handles the traversal group, including Estoma as well as
Traesto, Traport and Trafuri. `UseSummonSkill` handles summon records, including
Sabatoma and summon actions whose field-effect selector is zero. They preserve
separate native entry points despite identical bodies. Both prepare non-damage
bookkeeping, run the current skill's field effect, discard its returned verdict
and report flagged action success unconditionally.

`UseFieldEffectSkillAndReportSuccess` performs the same sequence for a separate
effect category with no record in the current Windows skill table. Its name
describes the native behavior; the original category remains unresolved.
`UseFieldEffectSkill` instead leaves the action result unmodified after running
the field effect. It discards the handler's return value too. `UseInertSkill`
prepares bookkeeping and reports success without invoking a field effect.

The shared preparation sets both actors' no-effect pick flags and clears the
reported condition, HP change and user's last change. It does not clear the MP
change, action result, target's last change or the cached skill.

`SELF_RECOVERY_SKILL_TYPE` names the dispatcher's whole-byte override for Self
Recovery: restore kind with magic mode. Retain the whole-byte store, which
replaces both packed fields, and leave the table/cached header unchanged; the
override applies only to the dispatcher’s copied effect header.

## Battle-tally skill selector

`UseBattleTallySkill` selects a target tally from the copied header's effect
byte and writes its `valueA` byte into that slot. Values outside zero through
`BATTLE_TALLY_SKILL_MAX_DIRECT_SELECTOR` fall back to `BATTLE_TALLY_ALL_BLOCK`.
The maximum direct selector is a native guard boundary, not an additional
`BattleTallyIndex` member or an array extent: selector fifteen passes the
guard despite the fifteen-entry array. Retain the unchecked write.

Fire blocking clears the ice-block tally; ice blocking clears the fire-block
tally. Other selectors leave those slots unchanged. The skill does not query
a hit, apply a condition or clear all tallies. It reports flagged success and
sets the battle-tally action outcome after storing the header's condition as
the reported condition. Preserve the repeated bookkeeping stores and initial
`BATTLE_ACTION_MISSED` result before that success report.

## Battle-tally reads, expiry and resets

`ReadOrExpireBattleTally` returns zero for a null combatant. Exactly
`BATTLE_TALLY_REMEMBER_AND_READ` remembers the supplied index and returns its
byte without random work. `BATTLE_TALLY_EXPIRE_REMEMBERED` selects the
remembered index; every other mode uses the supplied index. In the expiry path
a negative selected index returns minus one before random work. Neither path
adds an upper bound, and the remember/read path does not reject a negative
index.

Expiry compares the byte against the integer mean of three inclusive draws
from one through forty. The two additional samples are added to the initial
draw by `RandomAverage`. Strictly less clears the byte and remembers the
expired index; equality retains it. Return the byte after that check. The
value is not decremented, and these values are not a duration or a percentage.
Remembering a slot does not clear a previous expiry marker.

`ResetBattleTallyTracking` clears both remembered and expired indices before
target collection and after the report phase for a non-null actor. A qualifying action report
checks expiry against the current target, then may run the existing message
script if an expired index is stored. The reader itself displays no message.

`ClearBattleTallyPrefix` clears exactly fourteen leading bytes and preserves
the fifteenth. `ClearBattleTallyPrefixAndShield` performs that reset and then
clears the shield, retaining its repeated combatant-expression evaluation.
`ClearAllBattleTallies` separately clears all fifteen bytes. These reset
lengths are distinct from the tally skill's inclusive selector guard.

## Resistance queries and tally modes

`BattleTallyReadMode` is shared by skill-use and resistance declarations.
`CheckBattleProtection` and the three `Resolve*Resistance` functions forward
the native word without Boolean normalization. Current attack/hit callers
request `BATTLE_TALLY_REMEMBER_AND_READ`; remembered expiry remains a separate
action-report operation. A protection branch first observes a nonzero tally,
then invokes the reader and returns its protection verdict even if an expiry
mode clears the byte. The reader's return is discarded.

`ResolveActionResistance` returns immunity for a null actor. A nonzero
`halfRateForSameSide` together with a nonzero side relation returns the half
rate before checking protection or zombie state. Blocked protection becomes
`ATTACK_RESIST_PROTECTED`; negative reflect/absorb protection results pass
through unchanged. Normal protection selects a full rate for zombie plus
expel, a half rate for the fixed-half attribute, or the actor's stored
resistance byte. Five reserved byte encodings become signed special outcomes;
other byte values remain unchanged, including zero immunity. Attribute
indices remain unchecked.

`AttackResistanceRate` names the positive half/full rates, distinct from the
reserved record-byte encodings and signed special outcomes. The open native
word result carries ordinary rates and special outcomes; it is not a closed
result enum or Boolean.

`ResolveSkillResistance` writes the first effective header's attribute to its
word output, then fetches the header again for mode before resolving. Preserve
both lookups and their order. `ResolveItemResistance` writes the loaded item's
attribute, then resolves with magic mode regardless of the item's kind. Both
write the attribute before the resolver's null-actor return, and neither adds
output-pointer, record-ID or attribute validation.

## Equipment resistance multipliers

`ScaleResistanceByEquipment` receives the resolved resistance rate. It returns
that word unchanged for attributes outside the ten stored resistance columns,
including the fixed-half attribute, and for zero or negative resistance
outcomes. These early returns perform no item loads. Otherwise it initializes
ten attribute multipliers to one hundred and applies head, body, arms, legs,
accessory, weapon, gun, and ammunition in that order. Attachments and slot
quantities do not enter this formula.

`ApplyItemResistanceMultiplier` ignores item IDs below one. A positive ID
first decodes into the shared loaded record, even if its equipment code or
passive effect subsequently makes it inapplicable. A negative signed equipment
code rejects the item. Passive-effect bytes from `0x40` through `0x67` encode
ten attributes with four variants each. Subtract the first code, divide by
four to select the attribute, and use the remainder to select multipliers
zero, fifty, one hundred fifty, or two hundred percent. These packed codes
are distinct from the directly named passive-effect selectors.

Each item multiplies the selected signed-word multiplier, divides by one
hundred with signed truncation toward zero, then saturates to the signed-word
range. The calculated item percentage is itself a word before multiplication.
After all eight calls, the scaler multiplies the chosen accumulated multiplier
by the input resistance, divides by one hundred, and applies the same
saturation. Preserve each intermediate division and clamp: combining item
percentages or moving the clamp changes the result. The shared record after
return belongs to the last positive-ID decode that was reached, regardless of
whether its effect changed a multiplier. Neither function validates the
character or multiplier pointers.

The three local constant groups distinguish the ten-column extent, the
packed-code family and variants, and multiplier percentages. Multiplier
percentages act on the resistance rate; they are not additional special
resistance outcomes or extra members of `AttackAttribute`.

## Equipped attribute guards

`ItemGuardsAttackAttribute` returns false without decoding for item IDs below
one. Every positive ID first decodes into the shared loaded record. A negative
signed equipment code rejects the item; otherwise an attribute from fire
through electric, including ice and force, guards only when it equals the
record's unsigned attribute byte. There is no item-kind check or fallback
attribute, and decoding still occurs for positive items that do not guard.

`GetEquipmentAttribute` remains the shared byte accessor. Its consumers use
the same byte both for the equipped-item guard comparison and for picked
weapon, gun, and item attack attributes. Restricting its name or result to
guards would misrepresent those attack consumers. Unknown byte values remain
unchanged; the caller supplies the guard-range restriction.

`CountEquippedAttributeGuards` rejects attributes outside the ten stored
columns before reading the character. For an in-range attribute it checks all
eight slots in equipment order and sums their Boolean word results. It does
not stop at the first guard, deduplicate item IDs, or inspect attachments or
quantities. The shared loaded record reflects the last positive-ID decode,
even if no item guards the requested attribute.

The sole damage consumer, `ComputeSkillDamage`, queries this count for the
selected skill's attribute after rounding its hundredfold floating amount.
A nonzero count divides the signed dword damage by the named divisor two,
with truncation toward zero, once. Multiple guarded items do not stack further
halvings. Resistance, moon and random finalization follow this operation; item,
gun and weapon damage retain their independent formulas.

## Equipment details and quantities

The second word of `ItemStack` holds an eight-bit quantity, seven detail
bits and one attachment flag. `FillBagEntry` writes the detail before
adding to the quantity. `ReadBagEntry` returns the attachment flag, writes
the separate detail through its third argument and sets the output slot
quantity to one. The meaning of the detail bits is still unknown.

The equipment and preview routines use the same nine-entry mapping in separate
tables. Ammunition maps to −1, so `EquipItem` skips the detail write.
The magazine size, current load and available ammunition determine the
quantity in the slot. The preview handles ammunition and full-body armor
separately. For other items it writes the detail into the saved member
before restoring that copy. The accessory index reaches the first byte
of `returnPosition` immediately after the seven detail bytes. Both the
layout and the original write are preserved.
