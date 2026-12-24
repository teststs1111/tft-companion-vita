# Normalized TFT data schema

The C++ model is defined in `native/include/tft/catalog.hpp`.

## Core records

- `Champion`: stable provider ID, localized name, cost, ability text, trait IDs, recommended item IDs.
- `Trait`: stable ID, localized name/description, activation breakpoints.
- `Item`: stable ID, localized name/description, component IDs.
- `Augment`: stable ID, localized name/description, tier, and a policy/provider eligibility flag for statistics.
- `Composition`: roster, unit roles, optional 7×4 board coordinates (`board_x`, `board_y`), trait IDs, carry, summary, optional level progression (`level_progression` with level and champion IDs), and aggregate statistics.
- `CompositionAugmentSynergy`: composition/augment pair, metrics, sample size, set/patch, rank filter, optional region, provider and update timestamp. Non-demo synergy metrics require set and update provenance.
- `Statistics`: average placement, top-four rate, first-place rate, pick rate, sample size, set/patch, rank, region, provider and update timestamp.

## Data integrity rules

1. IDs are stable source identifiers, not translated display names.
2. References must resolve before a package is accepted.\n3. Board coordinates, when supplied, must be within columns 0–6 and rows 0–3.\n4. Level progression entries must use positive levels and valid champion IDs.
3. Synergy metrics are separate from standalone augment statistics.
4. All statistics carry their patch and filter metadata.
5. Demo records are only for UI development and must never be presented as live/current TFT statistics.
6. Do not infer or fabricate missing statistics.
7. A source adapter must be approved for redistribution before its data is bundled.

## JSON package example

The current UI package is `data/demo/catalog.json`. It is intentionally labelled DEMO and all metrics are illustrative. The runtime reads `app0:/data/catalog.json`; if loading fails, it falls back to the compiled demo catalog so the application remains launchable.

The production data pipeline must replace this demo package with a validated, attributable package for the selected set and patch. Never ship the demo values as real TFT recommendations.
