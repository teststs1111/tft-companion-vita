# Data packages

`catalog.json` is the app's normalized Japanese catalog. The top-level patch is the TFT game patch for curated composition data; static_data_version is the separate Riot Data Dragon export version (for example, 16.24.1). Do not display or compare the Data Dragon version as a TFT balance patch. It is refreshed automatically from Riot Data Dragon's current TFT exports by `.github/workflows/refresh-data.yml`.

Current package scope:
- Current-set champion names and costs; ability text and trait links are imported when present in the upstream export.
- Current-set trait names, descriptions, and breakpoints when present.
- Current-set item names, descriptions, and recipe references when present.
- Augment names, descriptions, and tier labels when present.

Known source limitations:
- The current Data Dragon export does not provide the composition rankings used by this app.
- Data Dragon does not consistently expose full champion ability text, champion-to-trait links, trait breakpoints, item recipes, or recommended builds across every set/export. The importer preserves these fields only when the upstream JSON supplies usable values; missing values remain empty rather than being guessed.
- Composition statistics and augment statistics remain separate datasets and must carry patch, rank, sample-size, and source provenance. Do not add win rates for Legends or Legend-based Augments.

The importer validates that all four static categories are present before atomically replacing the catalog. The build validates the package again and refuses to produce a release VPK from a demo or incomplete catalog.

Data Dragon source: https://developer.riotgames.com/docs/tft


## PS Vita user data override

The app checks its SDL per-app preference directory for `catalog.json` before loading the bundled `app0:/data/catalog.json`. The preference directory is the same directory used for `user.json` (resolved by `SDL_GetPrefPath("TFTCompanion", "TFTCompanion")`). To update the catalog without reinstalling the VPK, copy a validated normalized catalog to that directory as `catalog.json`, then restart the app. If the external file is missing or invalid, the bundled offline catalog remains in use. Favorites and comparison selections are stored separately in `user.json` and are not overwritten by catalog updates.

Static-data refreshes keep the curated composition patch (derived from each composition's statistics.patch) separate from static_data_version. If there is no single shared game patch, the top-level patch remains `unknown` rather than being populated with a Data Dragon version.
