# TFT Companion for PS Vita — Specification

## Product goal

A Japanese-language companion app on PS Vita, used as a second screen while the player plays the mobile version of Teamfight Tactics (TFT) on a phone. It is an independent reference tool; it does not read, inspect, or interact with the live game.

## Target platform

- PlayStation Vita homebrew, distributable as an installable VPK.
- VitaSDK + C++17.
- Touch and physical-button navigation.
- Offline-first: core reference data is stored locally.
- App code and game data are versioned separately so data can be refreshed without reinstalling the VPK.

## Main sections

1. Compositions
   - Search and filter the current set's compositions.
   - Detail pages: final board, level-by-level progression, carry/tank roles, recommended items, traits, and substitutes.
   - Statistics: average placement, top-four rate, first-place rate, pick rate, and sample count.
   - Sort by overall rating, average placement, top-four rate, first-place rate, or pick rate.
2. Items
   - Item recipes and component-to-completed-item lookup.
   - Reverse lookup from completed item to components.
   - Recommended and alternative items by champion/composition.
3. Augments
   - Japanese descriptions and categories.
   - Standalone statistics where the data provider and Riot policy permit them.
   - Composition-specific synergy information and sample size.
   - Keep standalone augment strength separate from composition/augment synergy.
   - Do not implement live-screen recognition or real-time pick instructions.
4. Champions and traits
   - Champion portraits, cost, ability, traits, and item recommendations.
   - Trait breakpoints and related champions.
5. Favorites and comparison
   - Save favorite compositions locally.
   - Compare two or three compositions, including board, traits, item needs, and statistics.

## Statistics rules

- Every statistic must show patch/set, rank filter, region (when available), sample size, and source/update timestamp.
- Never compare statistics from different patches or incompatible filters as if they were equivalent.
- Prefer sufficiently large sample sizes; show a low-sample warning rather than presenting unstable values as definitive.
- Use provider-defined metrics and attribution requirements.
- Confirm data-provider terms and Riot policy before distributing any derived data.
- Exclude any metric or feature disallowed by Riot policy; do not infer permission from a third-party site displaying it.

## Data architecture

Keep normalized app data independent from provider-specific source formats.

Suggested entities:
- SetInfo
- PatchInfo
- Champion
- Trait
- Item
- Augment
- Composition
- CompositionUnit
- CompositionItemRecommendation
- CompositionStatistics
- AugmentStatistics
- CompositionAugmentSynergy
- DataManifest

Each downloaded data package should include:
- schema_version
- set_id
- patch
- locale
- generated_at
- source_attribution
- checksums

Updates must be atomic: validate a complete new package before replacing the currently installed data. Preserve favorites and user settings across updates.

## UI / controls

- Design for the Vita 960x544 display.
- Large touch targets and readable text.
- D-pad/stick navigation, confirm, cancel, and shoulder-button page switching.
- Search/filter screens should remain usable with physical controls.
- Japanese font support is a required milestone before feature-complete release.

## Milestones

1. Buildable Vita application shell and CI artifact.
2. Japanese font backend and navigation framework.
3. Local data model, search, and item/augment/champion encyclopedias.
4. Composition list/detail and statistics.
5. Favorites and comparison.
6. Data update pipeline, validation, and offline fallback.
7. Device testing, performance/memory tuning, and release VPK.

## Current implementation status

The current build is a Japanese SDL2/VitaSDK application with touch and gamepad navigation, list/detail views, favorites, up to three composition comparisons, JSON catalog loading, and a validated VPK pipeline. The current Japanese static catalog is imported from Riot Data Dragon (94 champions, 50 traits, 170 items, and 346 augments at the current import). Composition rankings, full board progressions, champion ability/trait links, item recipes, and live-set recommendation data are not yet populated.

## Implemented vertical slice (current)

- Japanese rendering uses SDL2_ttf with Noto Sans JP. The font and its SIL Open Font License text are fetched during CI and bundled into the VPK.
- The UI has a seven-entry home menu and list/detail panels for compositions, items, augments, champions, and traits.
- Touch input, SDL game-controller button mapping, D-pad navigation, and a built-in Japanese kana keyboard for Vita-only search are wired.
- Composition lists can be sorted by average placement, top-four rate, first-place rate, and pick rate.
- Catalog data is loaded from a versioned JSON package. A clearly labelled demo catalog is used until approved live data sources are integrated.
- Favorites and comparison selections are persisted through SDL's per-app preference directory.
- CI validates catalog references, builds the Vita SELF/VPK, and checks required VPK contents before publishing the artifact.

## Remaining implementation work

- Replace demo catalog values with current-set data from approved sources.
- Complete item recipe graph and composition board/level progression visualization.
- Add composition/augment synergy sorting and filtering with rank/patch/sample provenance.
- Finish favorite management controls and composition comparison details such as board positions and level-by-level transitions.
- Implement safe data-package update/download and rollback.
- Test the VPK on a physical Vita and tune memory, font rendering, and input behaviour.

- The encyclopedia includes a dedicated trait page with activation breakpoints.
- Item details show both required components and completed items that use the selected component.
- Augment detail pages separate standalone statistics from composition/augment synergy and show patch/rank provenance. The data validator rejects standalone augment metrics unless the source adapter explicitly marks them eligible.

## Static data import

- `tools/data_converter/import_riot_ddragon.py` imports the current Japanese TFT static exports for champions, traits, items, and augments.
- The scheduled `refresh-data.yml` workflow checks daily and can also be run manually from GitHub Actions.
- The importer uses the Data Dragon version list, validates that the champion export is non-empty, and emits the app's normalized schema.
- Riot's Set 19.1 Unreal pipeline changed identifiers, JSON/image paths, and some text markup. The importer targets the new `tft-champion`, `tft-trait`, `tft-item`, and `tft-augment` exports.
- Static metadata does not include composition rankings or composition/augment synergy. Those remain separate provider-backed datasets and must include source, patch, rank filter, region where available, and sample size.
- The app must not show win rates for Legends or Legend-based Augments. Do not show live-game-derived recommendations or real-time prescriptions.
- Riot requires player-facing products to be registered, and static data is not a substitute for that registration. Review the current Riot TFT policy before distribution.
