cmake_minimum_required(VERSION 3.20)
project(karikari LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# VC ランタイムを静的リンク（VCRedist 不要にする）
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(karikari WIN32
    src/main.cpp
    src/window.cpp
    src/detach.cpp
    src/viewer.cpp
    src/decoder.cpp
    src/svg.cpp
    src/image_extra.cpp
    src/orientation.cpp
    src/navbar.cpp
    src/addressbar.cpp
    src/statusbar.cpp
    src/splitter.cpp
    src/filelist.cpp
    src/thumb_disk.cpp
    src/shelfview.cpp
    src/tree.cpp
    src/nav.cpp
    src/archive.cpp
    src/pdf.cpp
    src/settings.cpp
    src/cache.cpp
    src/stream_cache.cpp
    src/history.cpp
    src/stars.cpp
    src/prefetch.cpp
    src/media.cpp
    src/favorites.cpp
    src/bookshelf.cpp
    src/rating.cpp
    src/i18n.cpp
    src/fswatcher.cpp
    src/command.cpp
    src/help.cpp
    src/shell_open.cpp
    src/update_check.cpp
    src/icon_font.cpp
    src/theme.cpp
    src/path_info.cpp
    src/task_pool.cpp
    src/hover_preview.cpp
    src/context_menu.cpp
    src/viewer_toolbar.cpp
    src/toolbar_custom.cpp
    src/correction_view.cpp
    src/correction_dialog.cpp
    src/upscale.cpp
    src/slideshow.cpp
    src/deep_search.cpp
    src/network.cpp
    src/edit_menu.cpp
    src/gesture_overlay.cpp
    src/karikari.manifest
    res/karikari.rc
)

# lunasvg（SVG を描く。MIT。plutovg も一緒に入る。静的にリンクする）
include(FetchContent)
FetchContent_Declare(
    lunasvg
    GIT_REPOSITORY https://github.com/sammycage/lunasvg.git
    GIT_TAG v3.5.0
)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(LUNASVG_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(lunasvg)
target_link_libraries(karikari PRIVATE lunasvg::lunasvg)

# libwebp (WebPアニメーション対応)
set(WEBP_DIR ${CMAKE_SOURCE_DIR}/third_party/libwebp/libwebp-1.5.0-windows-x64)
target_include_directories(karikari PRIVATE ${WEBP_DIR}/include)
target_link_libraries(karikari PRIVATE
    ${WEBP_DIR}/lib/libwebpdemux.lib
    ${WEBP_DIR}/lib/libwebp.lib
    d2d1
    dxguid
    d3d11
    dxgi
    dwrite
    windowscodecs
    ole32
    comctl32
    shlwapi
    uxtheme
    dwmapi
    shcore
    windowsapp
    delayimp
)

# Media Foundation は使うときに読み込む（N エディションには無く、起動できなくなるため）
target_link_options(karikari PRIVATE /DELAYLOAD:MF.dll /DELAYLOAD:MFPlat.dll)

# PCH
target_precompile_headers(karikari PRIVATE src/app.h)

# Unicode
target_compile_definitions(karikari PRIVATE UNICODE _UNICODE)

# UTF-8 source + 警告レベル + 例外ハンドリング
target_compile_options(karikari PRIVATE /utf-8 /W4 /EHsc)

# Release 最適化: LTO（リンク時最適化）
if(MSVC)
    target_compile_options(karikari PRIVATE $<$<CONFIG:Release>:/GL>)
    target_link_options(karikari PRIVATE $<$<CONFIG:Release>:/LTCG>)
endif()

# ビルド後にDLLをexe横にコピー（クリーンビルドでも自動配置）
add_custom_command(TARGET karikari POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/third_party/libmpv-2.dll"
        "$<TARGET_FILE_DIR:karikari>/libmpv-2.dll"
)
# AI で高画質にする部品（作り方は ai/CMakeLists.txt）。無くても動く（その機能だけ使えない）
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/karikari_ai.dll")
    add_custom_command(TARGET karikari POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/third_party/karikari_ai.dll"
            "$<TARGET_FILE_DIR:karikari>/karikari_ai.dll"
    )
endif()

# === テスト ===
option(BUILD_TESTS "Build unit tests" OFF)

if(BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    set(gtest_force_shared_crt OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(karikari_tests
        tests/test_main.cpp
        tests/test_utils.cpp
        tests/test_json.cpp
        tests/test_archive_utils.cpp
        tests/test_filelist.cpp
        tests/test_nav.cpp
        tests/test_settings.cpp
        tests/settings_testable.cpp
        tests/test_task_pool.cpp
        tests/test_fswatcher.cpp
        tests/test_update_check.cpp
        tests/test_image_size.cpp
        tests/test_initial_language.cpp
        tests/test_theme.cpp
        tests/test_shelf.cpp
        tests/test_cache.cpp
        tests/test_thumb_cache.cpp
        tests/test_thumb_disk.cpp
        tests/test_viewer_toolbar_fit.cpp
        tests/test_toolbar_layout.cpp
        tests/test_sharp.cpp
        tests/test_text_format.cpp
        tests/test_click_zones.cpp
        tests/test_slideshow_logic.cpp
        tests/test_media_repeat.cpp
        tests/test_search_logic.cpp
        tests/test_network_path.cpp
        tests/test_shelf_sync.cpp
        tests/test_touch_math.cpp
        tests/test_apng.cpp
        tests/test_svg_utils.cpp
        tests/test_psd.cpp
        tests/test_lzh_names.cpp
        tests/test_page_gauge.cpp
        tests/test_epub.cpp
        tests/test_rating.cpp
        tests/test_correction.cpp
        tests/test_upscale.cpp
        src/fswatcher.cpp
        src/task_pool.cpp
    )
    target_include_directories(karikari_tests PRIVATE src/)
    target_compile_definitions(karikari_tests PRIVATE UNICODE _UNICODE)
    target_compile_options(karikari_tests PRIVATE /utf-8 /W4 /EHsc)
    target_link_libraries(karikari_tests PRIVATE
        GTest::gtest_main
        shlwapi
        ole32
        shell32
        comctl32
    )

    include(GoogleTest)
    gtest_discover_tests(karikari_tests)
endif()
