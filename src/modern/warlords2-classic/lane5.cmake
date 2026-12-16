# Classic game screen, end of game and army dialogs. dos_check reads literal source lists.
add_compile_definitions(W2C_LANE5_IMPL)

target_sources(warlords2_classic_core PRIVATE lane5_calls.c lane5_commands.c lane5_endgame.c lane5_messages.c lane5_stack.c lane5_cursor.c lane5_group_edit.c lane5_panel.c lane5_bonus.c lane5_route.c)

if(TARGET warlords2_classic_compare)
    target_sources(warlords2_classic_compare PRIVATE lane5_calls.c lane5_commands.c lane5_endgame.c lane5_messages.c lane5_stack.c lane5_cursor.c lane5_group_edit.c lane5_panel.c lane5_bonus.c lane5_route.c human_orders.c)
endif()
