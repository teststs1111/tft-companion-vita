# TFT Companion for PS Vita

日本語対応を目指す、PS Vita向けTFTサブ画面アプリ。スマートフォンでTFTをプレイしながら、Vitaで構成・アイテム・オーグメント・チャンピオン情報を参照する。

## Planned features

- 構成一覧・詳細、完成盤面、レベル別進行
- 構成統計（平均順位、TOP4率、1位率、使用率、試合数）
- アイテム合成・必要アイテム検索
- オーグメント図鑑・許可された統計・構成別相性
- チャンピオン・特性図鑑
- お気に入り・構成比較
- オフライン閲覧と、アプリ本体を再インストールしないデータ更新

## Project status

The repository now contains a VitaSDK/SDL2 application with Japanese text rendering, touch/gamepad navigation and a built-in kana keyboard, composition/item/augment/champion/trait reference screens, three-way composition comparison, long-list navigation, JSON catalog loading, locally persisted favorites, user-overridable offline catalog data, and automated VPK builds. A scheduled importer refreshes Japanese static champion/trait/item/augment metadata from Riot Data Dragon. Composition recommendations and ranking statistics are separate and are not fabricated by the static-data importer.

See [the specification](docs/SPECIFICATION.md).

## Build

The CI workflow builds inside the vitasdk/vitasdk container and uploads the generated VPK as a GitHub Actions artifact when the build succeeds.

Local build from a VitaSDK environment:

```sh
cmake -S . -B build \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Data policy

Do not redistribute third-party datasets until their terms, attribution requirements, and Riot policy compatibility have been checked. See [data package notes](data/README.md) and [the data converter plan](tools/data_converter/README.md).
