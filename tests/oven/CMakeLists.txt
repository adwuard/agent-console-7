cmake_minimum_required(VERSION 3.20)
project(oven_ui_test C)

set(LV "${SDK_ROOT}/src/third_party/liblvgl/v9/lvgl")
if(NOT EXISTS "${LV}/lvgl.h")
    message(FATAL_ERROR "Pass -DSDK_ROOT=/absolute/path/to/TuyaOpenSDK")
endif()
set(CES "${CMAKE_CURRENT_SOURCE_DIR}/../../source/embedded/src/ces_ui")
include(${CES}/embed_art.cmake)
include(${CES}/cursor_art/embed.cmake)
include(${CES}/pet_art/embed.cmake)
include(${CES}/recipe_art/embed.cmake)
include(${CES}/camera_art/embed.cmake)
set(TAL "${SDK_ROOT}/src/system/tal_image")
file(GLOB_RECURSE LV_SOURCES ${LV}/src/*.c)
file(GLOB FONTS ${CES}/fonts/*.c)
add_executable(oven_ui_test touch.c ${CES}/ces_oven.c ${CES}/ces_recipes.c
    ${CES}/ces_oven_voice.c ${CES}/ces_oven_control.c ${CES}/ces_intent.c ${CES}/ces_text.c ${CES}/ces_i18n.c ${CES}/ces_theme.c ${CMAKE_CURRENT_BINARY_DIR}/ces_recipe_art.c
    pet.c ${CES}/ces_speech.c ${CES}/ces_pet_motion.c ${CES}/ces_pet_frames.c ${CMAKE_CURRENT_BINARY_DIR}/ces_pet_art.c
    ${CES}/ces_duck.c ${CMAKE_CURRENT_BINARY_DIR}/ces_cursor_art.c
    ${CES}/ces_camera.c ${CES}/ces_pages.c ${CES}/ces_todo.c ${CES}/ces_cursor.c ${CMAKE_CURRENT_BINARY_DIR}/ces_camera_art.c
    ${TAL}/src/tal_image_jpeg_codec.c ${TAL}/src/tal_image_dither_core.c
    ${LV_SOURCES} ${FONTS})
# Resolve the real LVGL headers before the countdown-only stubs.
target_include_directories(oven_ui_test PRIVATE ${LV} ${LV}/.. ${TAL}/include ${TAL}/src ${CES} ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(oven_ui_test PRIVATE LV_CONF_SKIP=1 LV_USE_FONT_COMPRESSED=1
    LV_FONT_FMT_TXT_LARGE=1 LV_INDEV_REFR_PERIOD=30 LV_USE_STDLIB_MALLOC=1
    LV_COLOR_DEPTH=32 LV_LVGL_H_INCLUDE_SIMPLE=1)
target_link_libraries(oven_ui_test PRIVATE m)
enable_testing()
add_test(NAME oven_touch COMMAND oven_ui_test)

add_test(NAME agent_cursor COMMAND oven_ui_test cursor)
add_test(NAME assistant_pet COMMAND oven_ui_test pet)
set_tests_properties(oven_touch agent_cursor assistant_pet PROPERTIES TIMEOUT 45)
