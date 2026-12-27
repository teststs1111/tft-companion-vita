cmake_minimum_required(VERSION 3.16)

project(TFTCompanionVita LANGUAGES C CXX)

if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "VITASDK environment variable is not set. Build inside the VitaSDK environment.")
endif()

include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2_TTF REQUIRED IMPORTED_TARGET SDL2_ttf)

add_executable(tft_companion
    native/src/main.cpp
    native/src/catalog.cpp
    native/src/user_store.cpp
)

target_compile_options(tft_companion PRIVATE
    -Os
    -ffunction-sections
    -fdata-sections
)

target_link_options(tft_companion PRIVATE
    -Wl,--gc-sections
)

add_custom_command(TARGET tft_companion POST_BUILD
    COMMAND arm-vita-eabi-size $<TARGET_FILE:tft_companion>
    COMMENT "Report Vita executable section sizes"
)

target_include_directories(tft_companion PRIVATE
    native/include
    third_party
)

target_link_libraries(tft_companion PRIVATE
    SDL2::SDL2
    PkgConfig::SDL2_TTF
)

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/data/fonts")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/assets")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/data")
configure_file(
    "${CMAKE_SOURCE_DIR}/data/catalog.json"
    "${CMAKE_BINARY_DIR}/data/catalog.json"
    COPYONLY
)
configure_file(
    "${CMAKE_SOURCE_DIR}/assets/fonts/NotoSansJP-Regular.otf"
    "${CMAKE_BINARY_DIR}/data/fonts/NotoSansJP-Regular.otf"
    COPYONLY
)
configure_file("${CMAKE_SOURCE_DIR}/assets/tft/splash.bmp" "${CMAKE_BINARY_DIR}/data/splash.bmp" COPYONLY)
configure_file("${CMAKE_SOURCE_DIR}/assets/tft/icon0.png" "${CMAKE_BINARY_DIR}/assets/icon0.png" COPYONLY)
configure_file("${CMAKE_SOURCE_DIR}/assets/tft/pic0.png" "${CMAKE_BINARY_DIR}/assets/pic0.png" COPYONLY)
configure_file("${CMAKE_SOURCE_DIR}/assets/tft/startup.png" "${CMAKE_BINARY_DIR}/assets/startup.png" COPYONLY)
configure_file(
    "${CMAKE_SOURCE_DIR}/assets/fonts/OFL.txt"
    "${CMAKE_BINARY_DIR}/data/fonts/OFL.txt"
    COPYONLY
)

vita_create_self(eboot.bin tft_companion UNSAFE)

file(GLOB TFT_CHAMPION_BMPS "${CMAKE_SOURCE_DIR}/assets/tft/champions/*.bmp")
file(GLOB TFT_ITEM_BMPS "${CMAKE_SOURCE_DIR}/assets/tft/items/*.bmp")
set(TFT_GAME_ASSET_ARGS)
foreach(asset IN LISTS TFT_CHAMPION_BMPS)
    get_filename_component(asset_name "${asset}" NAME)
    list(APPEND TFT_GAME_ASSET_ARGS FILE "${asset}" "data/champions/${asset_name}")
endforeach()
foreach(asset IN LISTS TFT_ITEM_BMPS)
    get_filename_component(asset_name "${asset}" NAME)
    list(APPEND TFT_GAME_ASSET_ARGS FILE "${asset}" "data/items/${asset_name}")
endforeach()

vita_create_vpk(tft-companion.vpk
    "TFTC00002"
    eboot.bin
    VERSION "01.00"
    NAME "TFT Companion"
    FILE "${CMAKE_BINARY_DIR}/assets/icon0.png" "sce_sys/icon0.png"
    FILE "${CMAKE_BINARY_DIR}/assets/pic0.png" "sce_sys/pic0.png"
    FILE "${CMAKE_BINARY_DIR}/assets/startup.png" "sce_sys/livearea/contents/startup.png"
    FILE "${CMAKE_BINARY_DIR}/data/catalog.json" "data/catalog.json"
    FILE "${CMAKE_BINARY_DIR}/data/splash.bmp" "data/splash.bmp"
    FILE "${CMAKE_BINARY_DIR}/data/fonts/NotoSansJP-Regular.otf" "data/fonts/NotoSansJP-Regular.otf"
    FILE "${CMAKE_BINARY_DIR}/data/fonts/OFL.txt" "data/fonts/OFL.txt"
    ${TFT_GAME_ASSET_ARGS}
)
