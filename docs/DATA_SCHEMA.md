# Normalized TFT data schema

The C++ model is defined in `native/include/tft/catalog.hpp`.

## Core records

- `Champion`: stable provider ID, localized name, cost, ability text, trait IDs, recommended item IDs.
- `Trait`: stable ID, localized name/description, activation breakpoints.
- `Item`: stable ID, localized name/description, component IDs.
- `Augment`: stable ID, localized name/description, tier, and a policy/provider eligibility flag for statistics.
- `Composition`: roster, unit roles, trait IDs, carry, summary, and aggregate statistics.
- `CompositionAugmentSynergy`: composition/augment pair, metrics, sample size, patch and rank filter.
- `Statistics`: average placement, top-four rate, first-place rate, pick rate, sample size, set/patch, rank, region, provider and update timestamp.

## Data integrity rules

1. IDs are stable source identifiers, not translated display names.
2. References must resolve before a package is accepted.
3. Synergy metrics are separate from standalone augment statistics.
4. All statistics carry their patch and filter metadata.
5. Demo records are only for UI development and must never be presented as live/current TFT statistics.
6. Do not infer or fabricate missing statistics.
7. A source adapter must be approved for redistribution before its data is bundled.
