# Macro replacement literals

The AST constants audit follows compiled expansions but does not reliably
retain the spelling location inside a macro's replacement list.
For example, the function-like `ApplyWeaponPowerConditions` in
`include/Game/Attack.h` writes two power multipliers of `2` and a `while (0)`
scaffold; these are absent from the header's AST constant rows. The
`FinalizeAttackDamage` macro in the same header writes `2`, `-20`, `20`,
`100`, `0` and `0x7fffffff` in its damage logic. Its macro body likewise
needs a source-level review, including uses that the current compile database
does not expand. Object-like expressions also contain source-written values:
`WORLD_TRAVEL_SPAN` in `src/Game/worldtravel.c` uses `2` and `1` around its
named radius, while `FRAME_PERIOD` in `src/Platform/winmain.cpp` uses `1000`
and `1` around its named refresh rate.

`giten verify constants --macro-list [FILTER]` scans both function-like and
object-like `#define` replacement lists under `src/` and `include/`. It
prints written number spellings with their file, line, column, macro name and
kind, and writes `build/gen/macro_literals.tsv`. A normal
`giten verify constants` run writes the same report alongside its AST reports.
The scanner includes unexpanded
and conditionally inactive definitions, excludes comments and quoted text,
and fails if a source file changes during the scan.

`config/reviews/macro-literals.tsv` records a decision for each written site.
Its key includes the file, macro, token/conditional definition digest, and
literal occurrence. Comments and formatting are neutral; changed replacement
tokens or conditional contexts invalidate the review. Decisions are pending,
named definition, structural keep, formula keep, or deferred. A deferral needs
its next evidence. An object-like macro's own defining value can remain numeric
with a named-definition decision; a proposed substitution remains open until
it is applied and the obsolete literal row is removed.

`giten verify constants --init-macro-ledger` initializes missing reviews, and
`--extend-macro-ledger` appends new sites as pending without overwriting prior
decisions. `--macro-gate` checks this source-only inventory without parsing
translation units; combine it with `--gate` to also check the AST ledger.
`build/gen/macro_literal_reviews.tsv` joins current written sites with their
review reasons.

The macro report remains separate from the AST keep ledger. It includes
structural numbers such as `do { ... } while (0)` and named object-like
definitions whose values may already be justified. Macro sites do not count toward `config/constants.tsv`'s retail open floor;
the explicit macro gate rejects pending, stale, or unaccounted sites.
The scanner does not infer the expanded expression's type or claim that a
matching value in another macro has the same meaning.

## Reviewed macro families

The function-like macros in `include/Platform/Scene3D.h` retain their numeric
spellings. `DrawScreenQuad` and `DrawLitQuad` pass the four-vertex count to
`DrawPrimitive`. `SetQuadColor`, `SetQuadSpecular`, `TranslateBillboard` and
`ProjectBillboardRect` select fixed vertices by index `0` through `3`.
`SKIP_TEXT_PLANE` uses `1u` as the bit seed; `GetEffectBitmapOffsetY` shifts
the packed bitmap offset by one byte (`8` bits). `InitEffectBlitFx` and the
other statement macros use `while (0)` as a single-statement scaffold. These
are layout and bit-operation values, not names of additional enum members.

The function-like macros in `src/Script/scriptactor.c` retain their written
formulas pending script evidence. `AdjustActorSpoilAmount` tests adjustment
modes `1`, `2` and `3`, then sets the amount to `1`, adds `5`, or computes
`amount / 8 + 1`; it resets the mode to `0`. The mode's authored names need a
producer or script operand witness. `RollFixedContestValue` passes the
level-specific ranges `5..15`, `12..22` and `20..40` to `RandomAverage`.
`RollRelativeContestValue` passes `-20..20`, `0..30` and `10..40` to
`RandomPercent`. These are contest formulas, and their equal numbers do not
establish a shared enum. Their `while (0)` sites are statement scaffolds.

Other retained layout and packing values include the `256` palette entries
and `24`-bit reserved-channel shift in `include/Gfx/Bitmap.h`, and nibble
shifts `8` and `4` and glyph widths `8` and `16` in `include/Text/TextAttr.h`.
`ApplyEffectPalette` in `include/Gfx/Motion.h` now selects the last two
hardware palette entries with `PALETTE_SIZE - 2` and `PALETTE_SIZE - 1`.
`SelectNpcBillboardTexture` uses `OBJECT_TEXTURE_COUNT`, and
`GetPanelTextCell` uses `TEXT_PLANE_MAX_COLS`. The remaining Gfx, Ui and Util
function macros are mostly zero initializers, array bounds, vertex or cell
indices, and `while (0)` scaffolds; their written values still appear in the
report for review. [Game](game-macro-literals.md) and
[non-Game](non-game-macro-literals.md) macro notes record representative
unresolved families.

## Numeric meanings still open

`GetSceneSpriteOffsetX` in `include/Gfx/Blit.h` mirrors an image offset around
`79`, and `GetSceneSpriteOffsetY` shifts its offset by `3`. The geometry is
visible, but the authored unit or width behind those values needs sprite data
and caller evidence before a stronger name. `PackMidiVolumeMessage` in
`include/Sound/MidiStream.h` packs `0xb0`, `7`, and byte shifts
`8` and `16`; its byte layout is clear, but compare the WinMM message format
and consumers before replacing these with named constants.

Review the remaining macros at their use sites and restore proven domain
names or keep documented structural literals. Record each disposition in the committed macro
review ledger and use the macro gate to reject newly open sites. Preserve separate
identities for unrelated macros that happen to spell the same value.
