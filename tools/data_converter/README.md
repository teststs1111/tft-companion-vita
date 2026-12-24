# Data converter

The converter will transform permitted upstream static game data and separately sourced composition/statistics data into the app's normalized schema.

Responsibilities:
1. Fetch only sources whose terms permit this use.
2. Normalize provider-specific identifiers and fields.
3. Resolve localized strings and image asset paths.
4. Validate references (champion-to-trait, item recipes, composition units).
5. Generate a manifest and checksums.
6. Fail closed when required data is missing or a source schema changes.

Composition statistics must retain patch, rank, region, sample count, provider, and timestamp. Composition/augment synergy is a separate dataset from standalone augment statistics.

## Validation

Run the standard-library validator before packaging:

```sh
python3 tools/data_converter/validate_catalog.py data/demo/catalog.json
```

The GitHub Actions build runs this validation automatically. It checks stable IDs, references between items/champions/traits/compositions/augments, and the required provenance fields on statistics. It deliberately does not generate or estimate missing statistics.
