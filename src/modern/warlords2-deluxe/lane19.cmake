target_sources(warlords2_deluxe_objects PRIVATE
    dlane19_a_calls.c
    dlane19_a_dialog.c
    dlane19_a_rules.c
    dlane19_b_calls.c
    dlane19_b_number.c
    dlane19_b_peace.c
    dlane19_c_banner.c
    dlane19_c_calls.c
    dlane19_c_turn.c
    dlane19_d_calls.c
    dlane19_d_group.c
    dlane19_d_preview.c
    dlane19_d_victory.c
    dlane19_e_buy.c
    dlane19_e_buydraw.c
    dlane19_e_calls.c
    dlane19_e_vector.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE19_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane19_a_calls.c
        dlane19_a_dialog.c
        dlane19_a_rules.c
        dlane19_b_calls.c
        dlane19_b_number.c
        dlane19_b_peace.c
        dlane19_c_banner.c
        dlane19_c_calls.c
        dlane19_c_turn.c
        dlane19_d_calls.c
        dlane19_d_group.c
        dlane19_d_preview.c
        dlane19_d_victory.c
        dlane19_e_buy.c
        dlane19_e_buydraw.c
        dlane19_e_calls.c
        dlane19_e_vector.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE19_IMPL)
endif()
