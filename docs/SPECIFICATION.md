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

The first commit establishes a minimal SDL2 application shell and a GitHub Actions VitaSDK build workflow. The initial screen is a visual navigation scaffold; text rendering, Japanese font support, and real feature screens are not implemented yet.
