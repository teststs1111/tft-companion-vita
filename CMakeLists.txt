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

add_executable(tft_companion
    native/src/main.cpp
    native/src/catalog.cpp
)

target_include_directories(tft_companion PRIVATE
    native/include
)

target_link_libraries(tft_companion PRIVATE
    SDL2::SDL2
)

vita_create_self(eboot.bin tft_companion UNSAFE)

vita_create_vpk(tft-companion.vpk
    "TFTC00001"
    eboot.bin
    VERSION "01.00"
    NAME "TFT Companion"
)
