# The Pi build ships a single ELF. Embed the raw pixel planes at configure
# time so builds need neither image conversion tools nor runtime PNG support.
function(ces_image name width height format)
    string(TOLOWER "${format}" extension)
    set(input "${CMAKE_CURRENT_LIST_DIR}/${name}.${extension}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${input}")
    file(SIZE "${input}" length)
    if(format STREQUAL "RGB565A8")
        math(EXPR expected "${width} * ${height} * 3")
    else()
        math(EXPR expected "${width} * ${height} * 2")
    endif()
    if(NOT length EQUAL expected)
        message(FATAL_ERROR "Unexpected pixel data size in ${input}. Repack the image using the corresponding tools/pack_*.mjs script.")
    endif()
    file(READ "${input}" bytes HEX)
    string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
    set(code "
static const LV_ATTRIBUTE_MEM_ALIGN uint8_t ${name}_pixels[] = { ${bytes} };
const lv_image_dsc_t ces_art_${name} = {
    .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_${format},
                .w = ${width}, .h = ${height}, .stride = ${width} * 2 },
    .data_size = sizeof(${name}_pixels), .data = ${name}_pixels
};")
    set(art_source "${art_source}\n${code}" PARENT_SCOPE)
endfunction()
