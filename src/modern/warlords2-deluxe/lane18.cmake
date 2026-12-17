target_sources(warlords2_deluxe_objects PRIVATE
    dlane18_a_calls.c
    dlane18_a_items.c
    dlane18_a_newhero.c
    dlane18_b_calls.c
    dlane18_b_dialog.c
    dlane18_b_event.c
    dlane18_b_items.c
    dlane18_d_calls.c
    dlane18_d_items.c
    dlane18_d_level.c
    dlane18_e_calls.c
    dlane18_e_group.c
    dlane18_e_medal.c
    dlane18_e_move.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE18_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane18_a_calls.c
        dlane18_a_items.c
        dlane18_a_newhero.c
        dlane18_b_calls.c
        dlane18_b_dialog.c
        dlane18_b_event.c
        dlane18_b_items.c
        dlane18_d_calls.c
        dlane18_d_items.c
        dlane18_d_level.c
        dlane18_e_calls.c
        dlane18_e_group.c
        dlane18_e_medal.c
        dlane18_e_move.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE18_IMPL)
endif()
