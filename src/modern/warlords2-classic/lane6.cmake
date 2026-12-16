# Lane 6 (Wave 2): the city, production, capture, hero and items, and combat dialogs (7204, 7087, 6c1b, 67cc).
# Included by CMakeLists.txt; dos_check reads the literal source lists below.
add_compile_definitions(W2C_LANE6_IMPL)

target_sources(warlords2_classic_core PRIVATE lane6_calls.c lane6_city.c lane6_buy.c lane6_hero.c lane6_combat.c lane6_city_draw.c lane6_city_draw2.c lane6_city_ops.c lane6_city_ops2.c lane6_hero_draw.c lane6_hero_draw2.c lane6_hero_items.c lane6_buy_draw.c lane6_vector.c lane6_combat2.c)

if(TARGET warlords2_classic_compare)
    target_sources(warlords2_classic_compare PRIVATE lane6_calls.c lane6_city.c lane6_buy.c lane6_hero.c lane6_combat.c lane6_city_draw.c lane6_city_draw2.c lane6_city_ops.c lane6_city_ops2.c lane6_hero_draw.c lane6_hero_draw2.c lane6_hero_items.c lane6_buy_draw.c lane6_vector.c lane6_combat2.c)
endif()
