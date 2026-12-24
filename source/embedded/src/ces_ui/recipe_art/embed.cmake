set(art_source "#include \"lvgl.h\"")
foreach(dish bake roast broil pizza grill reheat warm cookies
             salmon potato veggies croissant wings brownie mushroom apple)
    ces_image(recipe_${dish} 420 210 RGB565)
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ces_recipe_art.c" CONTENT "${art_source}\n" @ONLY)
unset(art_source)
