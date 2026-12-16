# Lane 7 (Wave 2): user buttons, combat and fighting-order dialogs, map popups, strategic and tactical map drawing.
# Included by CMakeLists.txt; dos_check reads the literal source lists below.
add_compile_definitions(W2C_LANE7_IMPL)

target_sources(warlords2_classic_core PRIVATE lane7_calls.c army_info_popup.c army_sprite.c combat_dialog.c fight_order_screen.c map_popups.c map_view.c popup_box.c side_exploration.c strategic_colors.c strategic_layers.c strategic_paint.c strategic_vectors.c tile_popups.c user_buttons_dialog.c)

if(TARGET warlords2_classic_compare)
    target_sources(warlords2_classic_compare PRIVATE lane7_calls.c army_info_popup.c army_sprite.c combat_dialog.c fight_order_screen.c map_popups.c map_view.c popup_box.c side_exploration.c strategic_colors.c strategic_layers.c strategic_paint.c strategic_vectors.c tile_popups.c user_buttons_dialog.c)
endif()
