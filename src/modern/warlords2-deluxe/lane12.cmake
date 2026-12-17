target_sources(warlords2_deluxe_objects PRIVATE
    dlane12_a_move.c
    dlane12_a_test.c
    dlane12_a_calls.c
    dlane12_b_hero.c
    dlane12_c_session.c
    dlane12_d_army.c
    dlane12_d_calls.c
    dlane12_d_scenario.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE12_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane12_a_move.c
        dlane12_a_test.c
        dlane12_a_calls.c
        dlane12_b_hero.c
        dlane12_c_session.c
        dlane12_d_army.c
        dlane12_d_calls.c
        dlane12_d_scenario.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE12_IMPL)
endif()
