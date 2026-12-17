target_sources(warlords2_deluxe_objects PRIVATE
    dlane15_a_armies.c
    dlane15_a_calls.c
    dlane15_a_turn.c
    dlane15_b_calls.c
    dlane15_b_diplomacy.c
    dlane15_b_rivals.c
    dlane15_b_sites.c
    dlane15_b_stack.c
    dlane15_c_armies.c
    dlane15_c_calls.c
    dlane15_c_hero.c
    dlane15_c_items.c
    dlane15_d_calls.c
    dlane15_d_neutral.c
    dlane15_d_orders.c
    dlane15_d_scan.c
    dlane15_e_calls.c
    dlane15_e_conquest.c
    dlane15_e_press.c
    dlane15_e_rally.c
    dlane15_e_strike.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE15_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane15_a_armies.c
        dlane15_a_calls.c
        dlane15_a_turn.c
        dlane15_b_calls.c
        dlane15_b_diplomacy.c
        dlane15_b_rivals.c
        dlane15_b_sites.c
        dlane15_b_stack.c
        dlane15_c_armies.c
        dlane15_c_calls.c
        dlane15_c_hero.c
        dlane15_c_items.c
        dlane15_d_calls.c
        dlane15_d_neutral.c
        dlane15_d_orders.c
        dlane15_d_scan.c
        dlane15_e_calls.c
        dlane15_e_conquest.c
        dlane15_e_press.c
        dlane15_e_rally.c
        dlane15_e_strike.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE15_IMPL)
endif()
