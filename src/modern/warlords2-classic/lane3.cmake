# Lane 3 (Gap 7A): in-game city, army, stack, combat and signpost dialogs.
# Included by CMakeLists.txt; dos_check reads the literal source lists below.
add_compile_definitions(W2C_LANE3_IMPL)

target_sources(warlords2_classic_core PRIVATE lane3_entries.c fight_order_dialog.c stack_bonus_dialog.c stack_group_dialog.c signpost_dialog.c map_anim_cursor.c hero_inspect_items.c strategic_overlays.c army_popup.c)

if(TARGET warlords2_classic_compare)
    target_sources(warlords2_classic_compare PRIVATE lane3_entries.c fight_order_dialog.c stack_bonus_dialog.c stack_group_dialog.c signpost_dialog.c map_anim_cursor.c hero_inspect_items.c strategic_overlays.c army_popup.c lane3_blocks.c lane3_blocks_b.c)
endif()
