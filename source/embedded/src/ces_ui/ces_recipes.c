#include "ces_oven.h"
#include "ces_intent.h"
#include <string.h>

extern const lv_image_dsc_t ces_art_recipe_bake, ces_art_recipe_roast, ces_art_recipe_broil;
extern const lv_image_dsc_t ces_art_recipe_pizza, ces_art_recipe_grill, ces_art_recipe_reheat;
extern const lv_image_dsc_t ces_art_recipe_warm, ces_art_recipe_cookies;

extern const lv_image_dsc_t ces_art_recipe_salmon, ces_art_recipe_potato, ces_art_recipe_veggies;
extern const lv_image_dsc_t ces_art_recipe_croissant, ces_art_recipe_wings, ces_art_recipe_brownie;
extern const lv_image_dsc_t ces_art_recipe_mushroom, ces_art_recipe_apple;

/* The first seven IDs and settings are compatible with the original oven agent. */
const CES_RECIPE_T ces_recipes[CES_RECIPE_COUNT] = {
    {"bake",    CES_STR_DISH_CAKE,    180, 1800, "Bake a lemon loaf cake",    &ces_art_recipe_bake},
    {"roast",   CES_STR_DISH_CHICKEN, 200, 2400, "Roast chicken",             &ces_art_recipe_roast},
    {"broil",   CES_STR_DISH_GRATIN,  230,  600, "Broil a cheese gratin",     &ces_art_recipe_broil},
    {"pizza",   CES_STR_DISH_PIZZA,   220,  900, "Margherita pizza",          &ces_art_recipe_pizza},
    {"grill",   CES_STR_DISH_STEAK,   250,  480, "Grill a steak",             &ces_art_recipe_grill},
    {"reheat",  CES_STR_DISH_PASTA,   120,  300, "Reheat tomato pasta",       &ces_art_recipe_reheat},
    {"warm",    CES_STR_DISH_ROLLS,    80, 1800, "Keep dinner rolls warm",    &ces_art_recipe_warm},
    {"cookies", CES_STR_DISH_COOKIES, 175,  720, "Chocolate chip cookies",    &ces_art_recipe_cookies},
    {"salmon", CES_STR_DISH_SALMON, 190, 900, "Salmon with lemon", &ces_art_recipe_salmon},
    {"potato", CES_STR_DISH_POTATO, 210, 1500, "Crisp potato wedges", &ces_art_recipe_potato},
    {"veggies", CES_STR_DISH_VEGGIES, 200, 1200, "Roasted vegetables", &ces_art_recipe_veggies},
    {"croissant", CES_STR_DISH_CROISSANT, 185, 1080, "Butter croissants", &ces_art_recipe_croissant},
    {"wings", CES_STR_DISH_WINGS, 205, 1500, "Glazed chicken wings", &ces_art_recipe_wings},
    {"brownie", CES_STR_DISH_BROWNIE, 175, 1320, "Chocolate brownies", &ces_art_recipe_brownie},
    {"mushroom", CES_STR_DISH_MUSHROOM, 190, 960, "Stuffed mushrooms", &ces_art_recipe_mushroom},
    {"apple", CES_STR_DISH_APPLE, 180, 2100, "Lattice apple pie", &ces_art_recipe_apple},
};

/* Alias by title, not gallery position. Match a whole dish only: "pizza
 * or cookies" and arbitrary sentences must never choose a cooking program. */
static const struct {
    CES_STR_ID_E title;
    const char *names[10];
} aliases[] = {
    {CES_STR_DISH_CAKE, {"cake", "lemon loaf", "蛋糕", "檸檬蛋糕"}},
    {CES_STR_DISH_CHICKEN, {"roasted chicken", "rosemary chicken", "烤鸡", "烤雞", "迷迭香烤雞"}},
    {CES_STR_DISH_GRATIN, {"gratin", "焗烤", "芝士焗烤"}},
    {CES_STR_DISH_PIZZA, {"pizza margherita", "披萨", "披薩", "披沙", "比萨", "比薩", "匹萨", "瑪格麗特披薩", "ピザ"}},
    {CES_STR_DISH_STEAK, {"steak", "牛排", "烤牛排"}},
    {CES_STR_DISH_PASTA, {"pasta", "tomato pasta", "意面", "复热意面", "意麵復熱"}},
    {CES_STR_DISH_ROLLS, {"dinner rolls", "rolls", "餐包", "保温餐包", "餐包保溫"}},
    {CES_STR_DISH_COOKIES, {"cookie", "chocolate chip cookie", "饼干", "餅乾", "曲奇", "巧克力饼干", "曲奇饼干", "galletas", "クッキー"}},
    {CES_STR_DISH_SALMON, {"三文鱼", "三文魚", "烤三文鱼", "鮭魚", "檸檬三文魚"}},
    {CES_STR_DISH_POTATO, {"potatoes", "薯角", "土豆角", "烤薯角"}},
    {CES_STR_DISH_VEGGIES, {"vegetables", "烤蔬菜", "蔬菜", "时蔬", "烤時蔬"}},
    {CES_STR_DISH_CROISSANT, {"butter croissant", "可颂", "可頌", "黄油可頌", "牛角包"}},
    {CES_STR_DISH_WINGS, {"chicken wings", "鸡翅", "雞翅", "烤鸡翅", "蜜汁雞翅"}},
    {CES_STR_DISH_BROWNIE, {"chocolate brownie", "巧克力布朗尼"}},
    {CES_STR_DISH_MUSHROOM, {"mushrooms", "蘑菇", "烤蘑菇"}},
    {CES_STR_DISH_APPLE, {"苹果馅饼", "蘋果派"}}
};

static bool same_name(const char *key, const char *name)
{
    char normalized[128];
    return ces_intent_key(name, normalized, sizeof(normalized)) && !strcmp(key, normalized);
}

static bool dish_matches(const CES_RECIPE_T *dish, const char *key)
{
    if (!strcmp(dish->id, key) || same_name(key, dish->description)) return true;
    for (int lang = 0; lang < CES_LANG_MAX; ++lang) {
        if (same_name(key, ces_str_for_lang(lang, dish->title))) return true;
    }
    for (size_t i = 0; i < sizeof(aliases) / sizeof(aliases[0]); ++i) {
        if (aliases[i].title != dish->title) continue;
        for (size_t j = 0; j < sizeof(aliases[i].names) / sizeof(aliases[i].names[0]); ++j) {
            const char *name = aliases[i].names[j];
            if (!name) break;
            if (!strcmp(name, key)) return true;
        }
    }
    return false;
}

int ces_recipe_find(const char *id)
{
    char key[128];
    if (!ces_intent_key(id, key, sizeof(key))) return -1;
    int found = -1;
    for (int i = 0; i < CES_RECIPE_COUNT; ++i) {
        if (!dish_matches(&ces_recipes[i], key)) continue;
        if (found >= 0) return -1;
        found = i;
    }
    return found;
}
