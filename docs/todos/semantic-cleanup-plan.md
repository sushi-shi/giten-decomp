# Giten enum constant and function naming cleanup plan

Recover consistent, evidence-backed meanings for Giten's enums, constants,
and function names, and deliver those same meanings in the generated `source`
branch. Make the changes in `main`, where retail evidence and matching checks
exist, then regenerate and verify `source` from the accepted commit. A cleanup
is complete only when its declarations, producers, consumers, review records,
and exported source agree.

This implementation plan defines the review workflow and acceptance criteria.
The coverage tools and source-export verification below are available; semantic
review remains incomplete until their evidence ledgers pass. Current inventories
belong in ignored `build/` reports rather than frozen counts or scores here.

## Scope and ownership

Cover all project C and C++ units, project headers, inline helpers,
function-like and object-like macros, tables, resource identifiers, and the
tracked resource script. Review parameters, return values, fields, and locals
when they establish the contract of a function or constant being cleaned up.
Include declarations and functions without a score row. A matching function
can still have a misleading reconstructed name.

Both retail code and the `GITEN_COMPAT`/`GITEN_BUGFIX` arms retained by `source`
are in scope. Keep each view's evidence separate: a fix must not become
evidence that retail performed that operation. Do not modernize the algorithm,
change record layouts, or introduce gameplay fixes as part of naming work.

`main` remains the authored source. `source` remains generated, retains its
standalone MSVC 5.0 build, and receives every accepted semantic change through
the exporter. Shared exporter changes must also remain valid for `classic`.
Updating the hand-maintained `port` branch is a separate integration task;
do not regenerate or overwrite it.

Follow [AGENTS.md](../../AGENTS.md), [enum domains](../enum-domains.md),
[data attribution](../data-attribution.md), and
[generated branches](../branches.md). No Ghidra decompiler on `DDS.EXE`.
PC-98 is a naming and helper-boundary witness, not a Windows codegen oracle.

## What to adopt from HoMM1 and HoMM2

The reference implementations contain several different compiler targets.
Use their review mechanisms while preserving Giten's own compiler, boolean,
ownership, ABI, and banking rules.

| Reference mechanism | Evidence in the reference projects | Giten application |
| --- | --- | --- |
| Inventory before substitutions | HoMM1's constants audit records each literal's AST context and an open-count floor. | Keep Giten's existing constants audit; expose the semantic debt currently hidden behind accepted numeric spellings. |
| Review named constants as well as bare numbers | The later HoMM1 Buka and HoMM2 audits evaluate enum members, object-like integer macros, and integer `const` declarations. | Extend Giten's enum-only reuse inventory into a named-value inventory without treating equal values as interchangeable. |
| Follow declaration identity | Both later audits record the field, parameter, return, switch subject, or array receiving a value. | Group by the value's actual destination and representation, not just a number or name suffix. |
| Track file coverage | HoMM2 has a per-file `pending`/`reviewed`/`third-party` constants checklist. | Add a checklist that accounts for AST sites, macro bodies, conditional views, and deferred identities. |
| Record semantic reuse decisions | Both projects record `retain`, `canonical`, `reuse`, and `pending`, preserving each member's evaluated value. | Extend the existing Giten ledger instead of replacing reviewed decisions with a new blanket baseline. |
| Audit credible-looking names | HoMM1's naming pass follows writers and readers; HoMM2 checks formulas, callers, units, and side effects. | Review misleading names even when they contain no placeholder or address. |
| Distinguish original names from reconstructed labels | HoMM2's naming audit preserves witnessed public names despite surprising contracts. | Record name provenance; fix a reconstructed label without claiming recovery of an original spelling. |
| Propagate a contract through its callers | HoMM1 records parameter/local changes receiving another function's outputs. | Rename declarations, definitions, callback types, caller locals, and related constants together where they carry the same meaning. |

Concrete lessons from their naming work are useful review questions. HoMM1's
`BOAT_OCCUPIED_FLAG` was set when leaving a boat, so its name had reversed the
polarity. HoMM2's purported remaining-strength outputs were expected losses,
as the formulas' endpoints established. A value called a percentage was a
fraction. These are semantic checks that a spelling linter or exact object
match cannot perform.

Reference material inspected:

- [HoMM1 constants](../../../../homm1/homm1-decomp-buka/docs/constants.md)
  and [enum reuse](../../../../homm1/homm1-decomp-buka/docs/enum-reuse.md).
- [HoMM1 naming findings](../../../../homm1/naming-findings.md) and its
  [adventure naming ledger](../../../../homm1/homm1-decomp-buka/config/reviews/naming-adventure.tsv).
- [HoMM2 constants audit](../../../../homm2/homm2-buka/docs/constants-audit.md),
  [enum reuse](../../../../homm2/homm2-buka/docs/enum-reuse.md), and
  [per-file review ledger](../../../../homm2/homm2-buka/config/reviews/constants.tsv).
- [HoMM2 semantic naming audit](../../../../homm2/homm2-buka/docs/semantic-naming-audit.md)
  and [cleanup brief](../../../../homm2/constants-cleanup-brief.md).

These links refer to sibling local projects. The inspected HoMM1 Buka revision
is `efdfdf0fb0df55ad589249e657d37c7a8f058367`; HoMM2 is
`7c9582ff09829826e4f7670851408fcc7868e0a3`. Their Git histories contain the
applied changes, including HoMM1 `fda31d09` and `443c0166`, and HoMM2
`766393b3f`, `ab607ae14`, and `d2ea73ab1`. The external briefs are supporting
context, not instructions to copy their old worktree or release procedures.

## Review boundaries in Giten

Giten already has `GZ_ENUM_*` domains, width-preserving retail annotations,
an enum reuse ledger, an AST constants floor, deferred-identity reporting,
a written macro-literal census, and extensive boundary notes. Begin with
those facilities rather than importing a second audit framework.

The remaining gaps have distinct consequences:

1. `config/constants.tsv` has a zero open floor, but kept rows can contain
   `@identity-TODO` and wildcard spellings. Zero open means accounted for by
   the ledger, not that every meaning is recovered.
2. Macro replacement lists have their own census, ledger and `--macro-gate`,
   separate from the AST constants floor. An unused macro can still contain
   pending decisions when every compiled AST site is accounted for.
3. `verify/enum_reuse.py` includes named macros and integer `const` declarations
   alongside enums. Equal values remain reuse leads, not domain identity.
4. Per-file constants and semantic naming ledgers require human evidence.
   `unique-names` checks symbol identity consistency, not whether a function's
   name tells the truth.
5. Strict enum parsing can fall back to the retail view. C enums also allow
   conversions that a scoped C++ enum would reject. A successful census is
   not a complete proof that domains never mix.
6. Several prose inventories refer to earlier field spellings and unit
   counts. Resolve their anchors against current source before opening work.
7. The `source` exporter covers resources and enum annotations, with both
   build modes checked against main. Every accepted batch must repeat that
   parity check; a prior export does not prove the current revision.

## Phase 0 Restore a reproducible review environment

### Inputs and baseline

Use the existing main checkout. Keep scratch output under `build/`; do not
recreate a set of long-lived review worktrees.

```sh
nix develop
export GITEN_DIR=$PWD
giten init
python3 -m giten.graph.compdb
python3 -m giten.graph.compdb --check
giten build
giten verify status
```

Resolve local inputs using the [quickstart](../../README.md#quickstart) and
the pinned toolchain/runtime/library contracts. If local compiler/runtime
inputs are missing, restore those configured inputs first. Compile-database
generation must report an actionable setup error; do
not silently select a different compiler or SDK. A structural enum audit or
source-only macro census cannot replace current AST analysis or build parity.

### Generate the worklists

These commands already exist:

```sh
giten verify enum-domains
giten verify constants --gate
giten verify constants --deferred-list
giten verify constants --macro-list
giten verify enum-reuse
giten verify board --offset-fields
giten verify compiler-warnings
```

Run constants before enum reuse so the latter joins current literal data.
Preserve command status and full diagnostics in ignored logs. A failed parse,
missing header, absent unit, or stale compile database means incomplete
coverage, not an empty successful report.

Record which configured units and headers each analysis view covers. Matching
units come from `config/units.toml`; headers not reached from those units need
an explicit parse-only coverage decision. Inventory inactive macro text
lexically, and add the fixed-source view for identifiers and literals that
retail preprocessing excludes. Do not let a fixed-view result overwrite the
retail AST floor: reports must identify their view and deduplicate shared
spelling sites while retaining different meanings.

**Exit:** the toolchain and compile database work, every missing input is
resolved or explicitly blocks the affected check, and generated worklists
identify their actual coverage.

## Phase 1 Repair and verify source generation

Do this before a large naming pass so every later batch can be reviewed in
the same form that `source` users will receive.

### Resource script support

The exporter includes the tracked resource script and rejects unsupported
source forms. Keep `include/Giten/Resource.h` and resource-ID references
consistent. Treat `.rc` as resource source, with appropriate formatting and
preprocessing; do not route it through assumptions that only hold for a C
function body.

Align the standalone build with the main build's recovered resource path:
extract payloads from the user's original `DDS.EXE` into ignored output,
compile the exported `.rc` with the era RC tool, and link that result. Adapt
the existing resource extraction and RC implementation into standalone build
support rather than importing the matching scripts wholesale. Preserve
resource ordering, IDs, language, and payload bytes. Validate against both
main's candidate resource section and `giten rsrc check`.

The standalone build extracts original resource payloads and compiles the
exported `.rc`; the recovered script remains the build input. Merely exporting
`.rc` while linking a directly reconstructed `.res` would disconnect cleaned
resource names from that build. Keep binary resource payloads, executables,
libraries, and images out of the generated branch.

### Complete enum macro lowering

The exporter must continue to handle `GZ_ENUM_BEGIN/END`,
`BEGIN_SPLIT/END_SPLIT`, and `GZ_ENUM_STORAGE`, together with:

- `GZ_ENUM_FLAGS_BEGIN/END`;
- `GZ_ENUM_CONST_BEGIN/END`;
- `GZ_ENUM_PARAM`, `GZ_ENUM_RETURN`, and `GZ_ENUM_LOCAL`.

Preserve each annotation's retail expansion. A flags domain becomes its retail
typedef enum; a constant group becomes its anonymous enum; parameter, return,
local, and storage annotations become their proven retail scalar type.
Preserve enum and member names and explicit values. Update residual-scaffolding
detection so an unsupported `GZ_ENUM_*` form fails generation even if it was
never listed in `CLAIMS`. Do not permit a successful export with undefined
annotation macros hidden in its headers.

Preserve the stand-in headers and include sequence. Their removal can change
MSVC 5.0 codegen even when preprocessed tokens appear equivalent. Source's
readability comes from useful names and real owner headers; byte-preserving
retail storage spelling is intentional, not permission to change signatures
to enum types during export.

### Standalone build parity

Audit `build.json`, linker flags, libraries, runtime setup, object order, and
resource handling against the current main pipeline. Copy an existing
contract only where the standalone build needs it; avoid introducing another
independently maintained set of guessed flags or SDK declarations.

Preview generation uses:

```sh
giten branch source --working-tree
```

It writes `build/branch/source` and does not publish a branch or create a Git
worktree. It includes tracked files and staged new files, not arbitrary
untracked additions. Once the implementation is committed and source inputs
are clean, verify that exact committed revision:

```sh
giten branch source --ref HEAD --verify
```

Set `GITEN_RETAIL_EXE` to the real executable for full image comparison.
Without it, the verifier performs compile/object comparison only; that is
insufficient for the final acceptance of this plan.

The required comparisons are:

| Export mode | Reference | Acceptance |
| --- | --- | --- |
| Plain `source` build | Main's retail candidate objects and candidate EXE at the same commit | Objects equal except the existing COFF timestamp and `.file` normalization; EXE equal except PE link timestamp. |
| `source --fixes` build | Main's play objects and play EXE at the same commit | The same parity requirement, with the same bug-fix decisions. |
| Resource build | Main's recovered resource output and original payloads | IDs, language, ordering, and bytes agree under the existing resource check. |

This is source-export parity with main, not a claim that the whole candidate
EXE is identical to retail or that runtime behavior has been validated.

**Exit:** source generation succeeds, no reconstruction macros leak, resources
build from their exported source, and both source modes pass their own parity
checks. Verify `classic` as well when changing shared export transformations.

## Phase 2 Extend the inventories and review contracts

### Named values and their destinations

Extend `scripts/giten/verify/enum_reuse.py` using the later HoMM1/HoMM2
`constant_context.py` approach. Keep the existing enum reports and ledger;
add named-value reports under `build/gen/` for:

- every enum member, including explicitly valued and implicit members;
- object-like integer macros, including aliases and constant expressions;
- constant-initialized integer or enum `const` declarations at file, class,
  and function scope;
- each key's declaration, evaluated value, width/signedness where known,
  active compilation views, and usage contexts.

The context key should identify the destination declaration, using a Clang
USR where available and a deterministic owner/source anchor otherwise. The
readable label can say `argument 2 of X`, `return of Y`, `field Z`, `switch
subject`, or `index into table T`. Do not use a drifting line number as the
only identity. Macro expansions need both their use context and the written
definition location.

Rank reuse leads by common destinations and actual transport between
producers and consumers, then matching roles, then numeric overlap. Keep
the full coverage inventory: restricting the list to similar name suffixes
would miss disjoint member sets that travel through the same field.

Evaluate constants through the target-compatible compiler view, never host
Python `eval`. HoMM's C++ macro probes cannot simply be pasted into Giten's C
units. Use parse-only probes appropriate to the unit language and check
overflow, signedness, and unresolved expressions. Distinguish nonconstant
macros from numeric macros that failed evaluation. Record conditional
definitions and `#undef` cases; do not report a value from an unrelated view.
Probe declarations never enter the real MSVC build or committed game source.

Extend the reuse ledger with newly discovered macro/const groups as pending,
preserving every existing member and decision. Use the additive `--extend-ledger`
operation to append pending groups; reserve `--init-ledger` for a missing ledger.
Do not reinitialize the existing ledger. Retired members require an explicit
decision and an absence check, not an alias invented to satisfy the ledger.

### Macro literal dispositions

Keep `macro_literals.tsv` as the written-source census. Maintain the
`config/reviews/macro-literals.tsv` decision ledger, keyed by file, macro,
definition/view context, token role or occurrence, and spelling. Include
decisions for `name`, `keep-structural`, `keep-formula`, and `deferred`, with
a reason, canonical name where applicable, and next evidence for deferrals.

One decision may cover a genuinely repeated mechanical role such as the
`while (0)` wrapper. It must not silently cover all zeroes in the same macro:
a null pointer, result code, initializer, and wrapper condition can require
different decisions. A macro replacement change must invalidate affected
review coverage without depending only on line numbers.

Use `giten verify constants --macro-gate` alongside the AST constants gate.
It must detect new unreviewed sites, stale rows, mismatched decisions, and removed
replacement names. Keep the macro floor separate from the existing AST floor
so wider coverage cannot erase or raise that established floor. A definition
such as `#define SCREEN_WIDTH 640` already names a quantity; reviewing its
meaning is different from naming the `640` a second time.

### Per-file and naming review records

Maintain `config/reviews/constants.tsv` with one row per current project
source/header/resource file. Use `pending`, `reviewed`, `reviewed-deferred`,
and a narrowly justified `third-party` status. Record the reviewed source or
semantic digest, covered views, and evidence note. `reviewed` requires full
disposition with no deferred identities; `reviewed-deferred` requires an
explicit evidence boundary for each unresolved family. Modified relevant
source, new macro sites, or new conditional coverage invalidates completion.
An imported-file exemption must identify real provenance and must not exempt
locally authored integration code.

Maintain `config/reviews/naming.tsv` for semantic decisions about
functions and related identifiers. Its fields should identify the current
owner/declaration, optional retail RVA, identifier kind, current name,
decision, name provenance, contract, evidence anchors, and unresolved
question. RVAs are evidence keys here, never a naming scheme in game source.
Git records previous spellings; do not turn the ledger into a campaign diary.

Generate the naming coverage inventory from claims plus source declarations,
definitions, and macro helpers. Reconcile unclaimed helpers, declaration-only
targets, callback tables, and compiler-generated/library exclusions explicitly.
`giten verify naming` enforces coverage, current anchors, and
consistent rename completion. It cannot certify semantics automatically.

Keep new checks standalone while their coverage is being established. Run
`giten verify semantic-cleanup --jobs 4` to refresh both constants views, named
values, naming coverage and file reviews. These standalone semantic audits do
not run in `giten build verify`; that command verifies matching and modeling.

**Exit:** every in-scope written site and named value has a traceable inventory
entry; failed or missing coverage cannot masquerade as success; existing
decisions survive migration.

## Phase 3 Recover domain and function contracts

For each connected family, assemble a compact evidence record before editing:

| Question | Evidence to collect |
| --- | --- |
| What values enter? | All callers, data loaders, script operand readers, table initializers, defaults, and sentinel writers. |
| What interprets them? | Switch arms, comparisons, indexing, masks, arithmetic, messages, resource selection, and return consumers. |
| What representation is used? | Signed/unsigned load width, packed bits, serialized width, promotions, narrowing, and sentinel encoding. |
| What identity is justified? | Original symbols or declarations if any; SDK identity; resource/script strings; PC-98 correspondence; otherwise observed behavior. |
| What does the function promise? | Inputs and units, return domain, output arguments, state changes, allocation/ownership, failure paths, and no-op paths. |
| What remains unknown? | The specific missing producer, reader, resource witness, or cross-version correspondence. |

Read whole member sets and all known uses, not a single convenient caller.
Inspect assembly and ordered referents when current source might encode a
wrong assumption. Before implementation use `giten walls priors <rva>`,
`giten walls diagnose <rva> --asm`, `giten sema disasm <rva>`, and
`giten sema xref <rva>` as appropriate. For class methods include
`giten sema class <Class>` and the actual vtable slot/calling convention.

Separate these provenance categories in review decisions:

- **Original spelling:** an authentic symbol, declaration, or source witness
  tied to this implementation. Preserve it even when the name is surprising.
- **Established external API:** an SDK/CRT/COM contract matched to the call.
- **Behavioral name:** a reconstruction justified by observed operations and
  callers. It may be good and stable without being historically original.
- **Deferred identity:** a neutral current name with `@identity-TODO` and a
  specific missing witness. Do not replace it with an invented number alias.

A synthesized PDB, existing Giten label, or label copied into PC-98 analysis
is not independent original-name evidence. Cross-version correspondence must
establish which routine or value corresponds before transferring meaning.

## Phase 4 Clean up enums without conflating representations

Choose the representation after the evidence pass:

| Proven quantity | Representation |
| --- | --- |
| Closed set of mutually exclusive states or selectors | One canonical `GZ_ENUM_BEGIN` or `GZ_ENUM_BEGIN_SPLIT` domain. |
| Independently combinable bits | `GZ_ENUM_FLAGS_BEGIN`, with masks/combinations distinguished from individual states. |
| Extent, encoding bias, shift, coefficient, or sentinel for an open set | A constant group or an appropriate existing named macro; no fictitious closed domain. |
| Allocated handle, roster index, arbitrary object ID, or encoded union of values | Preserve its proven scalar representation and separate protocols until their boundaries are recovered. |
| Mixed-role transport such as state-dependent phase or generic message argument | Keep the transport representation; type the proven producer/consumer boundary rather than merging all transported domains. |

For a domain batch:

1. Establish the owner header from actual storage and API ownership. Giten
   requires one shared definition; do not copy HoMM2's TU-private enum policy
   over that rule or create a global catch-all constants header.
2. Preserve explicit retail values, gaps, negative sentinels, and range
   boundaries. A `_FIRST`/`_LAST` or `_BEGIN`/`_END` marker describes a range;
   an arbitrary member at the same number is not a range name.
3. Propagate `GZ_ENUM_STORAGE`, `PARAM`, `RETURN`, and `LOCAL` consistently
   through declarations and definitions, preserving independently proven
   widths. Keep bitfield widths and sign interpretation exact.
4. Keep conversions where representations actually change: file bytes,
   packed words, SDK calls, indexing, or mixed protocols. Do not insert casts
   at every use merely to silence strict diagnostics.
5. Decide `retain`, `canonical`, or `reuse` for candidate domains by full
   meaning. Direct transport of one quantity supports reuse. Matching zeroes
   or shared negative sentinels do not.
6. Update all supported use sites and the ledger in the same batch. Verify
   each moved member's evaluated value and current owner.
7. Build affected units, inspect diagnostics and referents, then inspect the
   generated source's declarations and standalone build result.

Do not copy HoMM storage proxies or C++20 `enum class` declarations into the
MSVC 5 C build. Giten's strict enum substitution is an analysis view and can
change narrow storage to an enum; it is not itself a layout oracle. Prove
layout and mangling with the retail build.

## Phase 5 Resolve constants by role

### Recover statement shape around assignments

Include assignments whose result feeds another expression in the source review:
call arguments, conditions, returns, initializers, comma operands and assignment
chains. KF1's local `scripts/kf/expression_assignments.py` is a useful AST
reference for distinguishing these from ordinary assignment statements and
`for` initializer/increment clauses. Comparative HoMM findings are leads;
Giten's native code decides the reconstruction.

Inventory both retail and fixed views, project headers and macro expansions.
Retain expansion and spelling locations, function/owner identity and every
compilation context. Distinguish SDK implementation assignments from project
arguments passed through SDK macros. Reject incomplete parsing, including
macro-generated loops whose clause boundaries cannot be established. Report
uncompiled branches separately; a successful subset is not a whole-project
census. Do not weaken diagnostics to manufacture a zero count.

For each family, inspect complete functions, declarations, actual member types,
callers, producers and consumers, then the native instructions and ordered
referents. Establish sequencing, short-circuit paths, terminating reads, alias
possibilities, conversions at each store, and the value ultimately returned or
passed. A chained narrow store can return a converted value; splitting it must
preserve that conversion. Moving an argument assignment ahead of a call must
respect the observed evaluation order and other arguments' side effects.

Try ordinary statements first, preserving actual source operations and owners.
Use shared values or recovered helpers only when their roles are independently
supported. Do not add fake locals, unused declarations, volatile carriers,
layout views or compiler perturbations. Test one hypothesis at a time with the
real MSVC 5.0 TU. Inspect instructions, constants and relocations as well as the
score; compare complete affected objects when practical.

Existing MAX 100 functions remain eligible for this user-requested semantic
cleanup, but their exact matches must survive. If the first statement form
changes code, investigate the types, ownership, helper boundaries, lifetimes
and control flow before retaining an exception. Keep the original exact source
when no supported clean form has yet passed; keep the remaining assignment
visible as unfinished work. Do not bank a lower match to close the inventory.

Propagate accepted shapes to generated `source` through the same committed
main revision. Require the matching/modeling gates and both standalone export
modes, including complete object and image parity. Reconcile affected semantic
review anchors only after fresh coverage confirms their contracts still hold.

Review each destination or operation as a family. The order is:

1. Use an existing canonical name when its domain and representation match.
2. Introduce a new name at the real owner when the quantity has a proved,
   useful identity and no current name.
3. Keep a structural or formula literal with a narrow, concrete reason when
   a name adds no semantic information.
4. Keep unresolved values explicitly deferred, with the next evidence needed.

Examples that must stay distinct include `ROSTER_SIZE` versus
`HUMAN_ID_LIMIT`, hardware palette size versus BMP palette size,
`MOUSE_BUTTON_STATE_UP` versus `MOUSE_BUTTONS_NONE`, and text-column stride versus pixel
width. `OppositeDirection`'s arithmetic constants are not the direction
members that happen to have the same numbers.

Audit the kept AST rows as well as the open list. Narrow wildcard rules that
currently hide several meanings. Check first-match precedence: a broad early
row can conceal a more precise later decision. Once a destination is proven
to belong to a named domain, its old keep row must not suppress that proven
replacement. Giten's current gate evaluates findings among open sites, so
add explicit detection for kept sites whose context now proves a name.

Preserve suffixes, sign, integer promotions, floating precision, and expression
grouping. Replacing a float literal with `static const` can introduce storage
or a relocation; a macro may preserve the intended literal form. Do not
deduplicate physically distinct retail data just because values match.
Follow [data attribution](../data-attribution.md) for literals and COMMONs.

Keep resource annotation values, RVA/DATA labels, original payload data, and
format offsets distinguishable from gameplay constants. Review table identity,
dimensions, and interpretation as a whole; avoid naming every payload byte.
Resource IDs must be renamed through both code and `.rc` references, retaining
their numeric identity and original order.

Use `NULL` for proven pointer-null sites. Follow Giten's existing `true`/`false`
and `b16`/`b32` policy, including C's definitions in `Ints.h`; do not import
HoMM1 VC4's ban on `true`/`false` or automatically turn any integer 0/1 into a
Boolean. A status result, mask, index, or truth-tested arbitrary integer is
not thereby a Boolean.

**Exit:** no unreviewed sites in the completed family, stale keep rows are
removed, deferred identities remain visible, and all substitutions preserve
retail numeric behavior and resource identity.

## Phase 6 Audit and propagate function names

Start with contract contradictions, then vague or provisional functions, then
cross-family consistency. Searching for `unknown`, address-shaped identifiers,
`Get`, `Check`, `Process`, or `Handle` is a way to find candidates, not a reason
to rename them.

For every reviewed function, check:

- whether a getter mutates state, consumes input, resets a latch, or allocates;
- whether `Is`/`Has` returns a Boolean, a mask, a count, a result code, or a
  sentinel-bearing index;
- whether `Free`/`Release` changes ownership or is an empty Windows hook;
- whether an output means requested, completed, remaining, lost, selected,
  hovered, or committed state;
- whether a value is an ID or index, absolute or relative direction, pixels
  or cells, frames or time, fraction or percent, inclusive limit or count;
- whether two equal bodies are separate API copies or one recovered helper;
- whether a callback, virtual slot, script table, or external declaration
  constrains identity independently of the body.

Retain original names with surprising contracts; record the contract in the
appropriate documentation. For reconstructed names, prefer a precise verb
and the owning operation, without inventing emotional, narrative, or resource
meaning that callers do not establish. A no-op Windows hook can legitimately
retain the legacy API name when a platform witness establishes that contract.

Apply a rename as a closed dependency set:

1. Map the current declaration/definition to its retail identity and inspect
   every reference, including function pointers and registration tables.
2. Change declaration, definition, forward declarations, callback typedefs,
   and direct uses together. Keep parameter/return types and calling
   conventions unchanged in a spelling-only batch.
3. Align caller locals and out-parameter names where they carry the same
   contract. Preserve declaration order and lifetime.
4. Update active configuration selectors and evidence anchors that refer to
   the old source identity. Let claim extraction regenerate mangled names;
   do not create address-derived aliases or compiler-ordinal patches.
5. Search macro bodies, conditional branches, and string-based registration
   separately. Change a string only if it is actually a source registration
   key being renamed, never merely because it spells the same word.
6. Rebuild and verify the same RVA remains correctly claimed, every call
   still targets the intended body, and symbol names remain injective.

`giten lsp refs` and `hover` help trace identity. The current
`giten lsp rename` command is a class-member renamer, not a general free-function
renamer. Use its dry run for supported member changes and inspect macro and
inactive-branch omissions. For free functions use bounded, reviewed edits
of resolved references, or extend the existing rename tool deliberately;
do not advertise unsupported CLI syntax.

Name changes can affect MSVC symbol handling, data order, or matching identity.
Do not copy HoMM's historical frame-slot or storage aliases merely to restore
output. Any required identity mapping must have Giten evidence and use the
existing identity machinery.

**Exit:** the family has a reviewed contract, names agree across its whole
use chain, no live old reference remains unintentionally, and main/source
comparisons validate the resulting implementation.

## Phase 7 Work through concrete Giten families

Use this order to prove the process on contained boundaries before entering
the large shared state and battle domains. These are investigation targets,
not preapproved semantic renames.

| Order | Family and owners | First investigation | Required disposition |
| --- | --- | --- | --- |
| 1 | Text attributes and mouse input: `TextAttr.h`, `TextPlane.h`, `Mouse.h`, `font.cpp`, input callers | Separate color selector from palette color; per-button state from whole-button mask; encoded character threshold from glyph width. | Demonstrate valid reuse and justified retention in small domains, including exported macro bodies. |
| 2 | Shared view dimensions: Game view predicates, `Platform/Scene3D.h`, hotspot code | Prove that the 640 by 328 limits bound the same view; determine a C-compatible shared owner without importing platform internals. | One canonical dimension where ownership is established; retain unrelated text, gauge, and sprite dimensions. |
| 3 | Sound and image encodings: `MidiStream.h`, sound units, `MapEffectSoundId`, `MapScriptSoundId`, `Blit.h` | Trace MIDI fields against SDK/format evidence; inspect sound resources and scripts, including the asymmetric mapping for ID 59; prove sprite origins before naming 79 and 3. | Format constants separated from unresolved resource IDs; no guessed sound enum or symmetric replacement table. |
| 4 | State-machine protocols: `GameState`, `statestack.c`, `waitstate.c`, script state handlers | Trace state-discriminated phase/step values and all input-mask producers. | Domain-local phases, preserved generic transport, and explicit unresolved wait-mask bits. |
| 5 | Party, roster, and list results: `partyaction.c`, `character.c`, list-menu consumers | Track position versus roster slot versus object ID; inspect positive result payloads as well as negative sentinels. | Open result protocols remain open; only genuinely identical quantities share names/types. |
| 6 | Script selectors and actor formulas: `ScriptOperand.h`, `scriptactor.c`, script readers | Audit every `ReadContestValues` caller, including `CharacterStat` and `ContestStat`; trace adjustment modes in macro producers. | A justified mixed-selector boundary or proven unified domain; formula coefficients reviewed separately from modes. |
| 7 | Fusion and combat: `Fusion.h`, `FusionSummaryKind.h`, `Attack.h`, skill and battle units | Separate summary kinds, result codes, stat selectors, packed flags, masks, clamps, and multipliers; inspect the complete producer/consumer sets. | Consistent semantic contracts without flattening distinct result domains or packed representations. |
| 8 | Record-driven identities: item/skill tables, `CellCode.h`, map decoding, event flags | Use actual Windows records, messages, scripts, and independently matched PC-98 witnesses for unresolved values. | Supported names or precise deferrals for unused kinds, ambiguous traps/cells, and bank selectors. |
| 9 | Platform API names: `ResetCachedImageHandle`, `ClearMaskView`, `TickFrameCount`, `EndSaveRenderMode`, `InvalidateSelectedHotspot` | Reconcile body, every caller, legacy counterpart, duplicate-copy identity, and ownership. | Behaviorally honest names or retained witnessed APIs; separate copies stay distinct until identity is proved. |
| 10 | Graphics/resource contracts: `RenderEnemy`, `ReadWorldMapColorCode`, `AnimateDoor`, `Resource.h`, `Giten.rc` | Recover flag roles, color-to-code meaning, mesh ownership, and resource consumers. | Only supported render/resource names; numeric IDs, layout, order, and payloads preserved in both source builds. |

Use the existing [enum boundaries](enum-boundaries.md),
[constant identities](constants-handoff.md),
[Game macros](game-macro-literals.md),
[non-Game macros](non-game-macro-literals.md), and
[platform identities](platform-gfx-sound-identities.md) as evidence indexes.
Resolve stale field names against current headers before carrying their
questions into a new ledger. Remove resolved questions or update the existing
entry; do not create parallel handoff documents for the same site.

## Phase 8 Verify each batch under Giten rules

Keep a batch to one connected domain or API contract. Separate a name-only
change from a structural retyping or helper recovery unless the evidence
requires them to be reviewed together.

Before the edit, inspect source fingerprints, CUR/MAX/HIST, priors, and the
affected header's consumers. After the edit:

```sh
giten match <unit-or-source>
giten build
giten verify enum-domains
giten verify constants --gate
giten verify enum-reuse
```

Use the full build when a header or rename spans units. Inspect the first
real instruction or referent difference where output changes; run
`giten walls semdiff <rva>` and `giten verify assert-relocs <rva>` where
needed. Keep `data_matching = true`. Ordered relocations and addends matter;
a fuzzy score alone cannot approve a semantic change.

Review the actual fingerprint result. The current AST fingerprint reduces
equivalent named constants to their values, so a literal-to-name substitution
need not reset MAX. Unchanged-function CUR dips keep MAX. Actual function
edits reset it according to the current policy; `giten match` records relevant
syntactic recovery debt. Do not reopen unrelated dips or manipulate declarations
to hit a favorable compiler state.

Evidence-backed headers, domains, and names survive unrelated TU-state dips.
Use the matcher and wall diagnosis order if a meaningful divergence appears:
referent, inline/call set, control flow, then register/schedule. This naming
plan does not authorize a permutation campaign. Keep exact matches that need
rule exceptions with their allow entry and
`docs/todos/rule-exceptions.tsv` row, as required by AGENTS.md.

For source/modeling edits, compile/compare is the verification. Do not add
retail snapshots, spelling tests, or tests that simply duplicate a new gate's
implementation. For tooling changes, run the affected commands against real
inputs and the relevant retained small controls: safe writes, scoring/banking,
data identity, or the data-matching switch when those contracts change.
An exporter refactor is exercised by generation and actual standalone object
and image parity, not by a large expected-text fixture.

Before preparing a batch for merge:

```sh
giten build verify
giten verify readme
```

Run the relevant standalone cleanup gates as well. Include the generated
README score block after the final build; do not manually edit scores or
commit build artifacts. Stage only the focused source, configuration decisions,
current explanatory docs, and required baseline changes. Once the source
revision is committed, run source export verification against that exact
commit, including both build modes.

## Phase 9 Publish the reviewed source branch

Source delivery is part of completion, not an optional documentation export.
All substantive source changes must already be reviewed and committed on main,
and the exported revision must match the source inputs used for comparison.

1. Build and verify the final main revision, including the standalone cleanup
   checks and README regeneration required above.
2. Generate and verify `source` from that committed revision with the original
   executable supplied. Inspect exported headers, macros, public function
   families, resource script, and standalone instructions for readability and
   correct semantic names.
3. Confirm there are no stale old identifiers, unsupported enum annotations,
   matching labels, or accidental binary payloads in the export. Check retail
   and fixed conditional arms separately.
4. Publish locally with the existing generator:

   ```sh
   giten branch source --ref HEAD --verify --publish
   ```

5. Check the generated commit's `Generated-By` and `Source-Commit` trailers,
   and confirm it contains exactly the verified export. Re-running generation
   from the same inputs must be idempotent.
6. The current publisher creates `build/source` as a worktree. Remove that
   clean generated worktree with `git worktree remove build/source` after
   verification/publication so the workspace returns to main only. Keep the
   `source` branch itself. Preview and verification alone need no worktree.
7. If remote publication is requested, push with the documented explicit
   expected-tip lease. Source publication replaces a generated root commit;
   do not use an unrestricted force push or silently replace a hand-edited
   branch. No remote push is required merely to write this plan.

Do not hand-edit generated files to repair a missed rename, macro expansion,
or resource reference. Fix the main source or exporter and regenerate.
Review ledgers and full evidence stay on main because generated branches omit
`config/` and `docs/`. The source README's provenance must lead readers back
to the authoritative revision. Stripped `@identity-TODO` comments must never
be taken as evidence that an unresolved name became certain during export.

## Suggested implementation sequence

| Change set | Dependencies | Reviewable deliverable |
| --- | --- | --- |
| A Toolchain and inventory setup | Local executable, SDK, compiler and pinned link inputs | Working compile database and fresh coverage reports; fix stale setup fallback only if needed. |
| B Source exporter repair | A for build parity | Complete enum lowering, `.rc` support, standalone resource/link parity, both source modes verified. |
| C Named-value and context inventory | A | Macro/const evaluation, destination contexts, additive ledger migration, explicit view coverage. |
| D Review coverage gates | C | Macro dispositions, per-file coverage, visible deferred debt, stale/proven-kept checks, naming inventory. |
| E Small pilot families | B, C, D | Text/input and view-dimension reviews, including a justified non-merge and an end-to-end source export. |
| F Connected subsystem batches | E | The remaining Phase 7 families in small commits, each with contracts, source edits, dispositions, and comparisons. |
| G Whole-tree reconciliation | F | Every file/domain/function accounted for; unresolved evidence bounded; stale docs and selectors reconciled. |
| H Source delivery | G | Verified generated source commit from the accepted main revision, with only main left checked out. |

Avoid a calendar estimate until the fresh inventory separates mechanical
substitutions from evidence research. Domain ownership and header fan-out
determine batch size. Broad header migrations should be serialized with their
consumers; the plan does not depend on parallel agents or additional worktrees.

## Completion criteria

Report semantic progress and coverage separately from matching:

- Every in-scope file and compilation view is inventoried; no parse failure,
  unexpanded macro, unreachable header, or resource-only file is silently
  omitted.
- Open AST literals remain at the existing floor; macro sites and named
  macro/const groups have their own complete reviewed dispositions.
- Wildcard keeps are bounded to a demonstrated role. No kept site suppresses
  a replacement newly proved by its domain.
- Every reuse decision accounts for its complete member set and current
  owner without changing values. Equal-number non-merges have concrete reasons.
- Functions and related identifiers have accurate contracts, provenance,
  current anchors, and consistent callers. Authentic original names remain
  authentic; behavioral names are not presented as recovered spellings.
- Deferred identities are enumerated with missing evidence and a next check.
  There are no unreviewed items concealed as `reviewed`, and no fabricated
  names introduced to drive the deferred count to zero.
- Main passes the required build/MAX and referent gates; necessary exceptions
  and syntactic recovery debt follow the existing repository policy.
- `source` carries the same accepted enums, constants, resource names, and
  function names. Both standalone modes build and match the corresponding
  main outputs under the existing narrow normalization rules.
- The source commit identifies the accepted main commit, regeneration is
  repeatable, no generated build state is committed, and only main remains
  checked out after publication.

Distinguish **review complete with bounded unknowns** from **all identities
recovered**. The former is achievable without inventing missing source
history; the latter requires the additional witnesses recorded by each
deferred decision.
