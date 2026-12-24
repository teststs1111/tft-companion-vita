# Data packages

`catalog.json` is the app's normalized Japanese static catalog. It is refreshed automatically from Riot Data Dragon's current TFT exports by `.github/workflows/refresh-data.yml`.

Current package scope:
- Current-set champion names and costs.
- Current-set trait names.
- Current-set item names.
- Augment names and descriptions.

Known source limitations:
- The current Data Dragon export does not provide the composition rankings used by this app.
- This normalized package currently does not include champion ability descriptions, champion-to-trait links, trait breakpoints, item recipes, or recommended builds.
- These fields are intentionally left empty rather than filled with guesses.
- Composition statistics and augment statistics remain separate datasets and must carry patch, rank, sample-size, and source provenance. Do not add win rates for Legends or Legend-based Augments.

The importer validates that all four static categories are present before atomically replacing the catalog. The build validates the package again and refuses to produce a release VPK from a demo or incomplete catalog.

Data Dragon source: https://developer.riotgames.com/docs/tft
