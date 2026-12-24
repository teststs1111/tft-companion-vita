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
