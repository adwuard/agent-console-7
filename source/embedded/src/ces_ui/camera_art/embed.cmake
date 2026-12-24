set(camera_source "#include <stdint.h>\n")
foreach(name pizza cookies)
    set(input "${CMAKE_CURRENT_LIST_DIR}/${name}.frames")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${input}")
    file(READ "${input}" bytes HEX)
    string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
    string(APPEND camera_source "
const uint8_t ces_clip_${name}[] = { ${bytes} };
const uint32_t ces_clip_${name}_len = sizeof(ces_clip_${name});\n")
    unset(bytes)
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ces_camera_art.c" CONTENT "${camera_source}" @ONLY)
unset(camera_source)
