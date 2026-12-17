target_sources(warlords2_deluxe_objects PRIVATE
    dlane14_a_army.c
    dlane14_a_blocks.c
    dlane14_a_calls.c
    dlane14_a_disband.c
    dlane14_a_sort.c
    dlane14_b_calls.c
    dlane14_b_find.c
    dlane14_b_strat.c
    dlane14_c_calls.c
    dlane14_c_ftorder.c
    dlane14_c_garrison.c
    dlane14_d_calls.c
    dlane14_d_odds.c
    dlane14_d_view.c
    dlane14_d_war.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE14_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane14_a_army.c
        dlane14_a_blocks.c
        dlane14_a_calls.c
        dlane14_a_disband.c
        dlane14_a_sort.c
        dlane14_b_calls.c
        dlane14_b_find.c
        dlane14_b_strat.c
        dlane14_c_calls.c
        dlane14_c_ftorder.c
        dlane14_c_garrison.c
        dlane14_d_calls.c
        dlane14_d_odds.c
        dlane14_d_view.c
        dlane14_d_war.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE14_IMPL)
endif()
