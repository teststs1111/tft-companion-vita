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

The repository currently contains the first SDL2 Vita application shell, an initial VitaSDK GitHub Actions workflow, and the product/data specification. The current screen is only a navigation scaffold. Japanese text rendering and gameplay reference features are still under development.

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
