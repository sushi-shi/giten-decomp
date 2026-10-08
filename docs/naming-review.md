# Semantic naming review

`giten verify naming` inventories project functions, prototypes, and
function-like helpers in the retail and fixed source views. It joins source
declaration identities to the retail model, including complete constructor
and destructor manglings. Library and compiler-generated claims are listed
separately; missing source-body coverage is a fatal finding.

The command writes `build/gen/naming_inventory.tsv` and
`build/gen/naming_claims.tsv`. Declaration locations, signatures, parameter
names, references, active views, and source digests are review leads. Neither
a source label nor an exact object proves that a reconstructed name was the
developer's original spelling.

`config/reviews/naming.tsv` records current decisions. Use `--init-ledger`
only for a missing ledger, and `--extend-ledger` to append new identities as
pending while preserving prior decisions. Completed entries require a
contract, evidence anchors, and provenance: original spelling, an established
external API, a behavioral reconstruction, or a deferred identity. Deferred
entries also require their next evidence. Changed declarations, bodies, names,
or retail identity invalidate completed reviews. Git holds previous spellings.

Review the whole producer/consumer chain. A getter can reset a latch; a result
can be a count or index rather than a Boolean; an empty Windows hook cannot
establish the legacy ownership contract. Preserve witnessed original names
with surprising contracts and document what they do. Change reconstructed
names only when the body, callers, data, and relevant platform witnesses
support the stronger meaning.

Renames update declarations, definitions, callbacks, and callers together.
Keep parameter and return representations unchanged for a spelling-only
batch. Compile with the real MSVC profiles, verify ordered referents, and
refresh source claims rather than introducing compatibility aliases.
Regenerate and compare both `source` modes from the accepted main revision.

The audit remains standalone while semantic coverage is being completed.
Pending entries keep it nonzero; they do not disappear behind a clean normal
build or an exact match score.

`giten verify semantic-cleanup` refreshes both literal views, named values,
naming coverage, and the per-file checklist in one explicit verification
path. All independent audits run even while reviews remain open. A successful
result requires their ledgers to agree with the current source; run the normal
`giten build verify` and source-export parity checks as well before delivery.
