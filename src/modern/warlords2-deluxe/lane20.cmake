target_sources(warlords2_deluxe_objects PRIVATE
    dlane20_a_calls.c
    dlane20_a_raze.c
    dlane20_a_units.c
    dlane20_b_calls.c
    dlane20_b_report.c
    dlane20_b_ruin.c
    dlane20_c_calls.c
    dlane20_c_dialog.c
    dlane20_c_quest.c
    dlane20_d_assign.c
    dlane20_d_calls.c
    dlane20_d_dialog.c
    dlane20_d_progress.c
    dlane20_d_reward.c
    dlane20_e_calls.c
    dlane20_e_sage.c
    dlane20_e_site.c
    dlane20_f_calls.c
    dlane20_f_sage.c
    dlane20_g_calls.c
    dlane20_g_live.c
    dlane20_g_select.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE20_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane20_a_calls.c
        dlane20_a_raze.c
        dlane20_a_units.c
        dlane20_b_calls.c
        dlane20_b_report.c
        dlane20_b_ruin.c
        dlane20_c_calls.c
        dlane20_c_dialog.c
        dlane20_c_quest.c
        dlane20_d_assign.c
        dlane20_d_calls.c
        dlane20_d_dialog.c
        dlane20_d_progress.c
        dlane20_d_reward.c
        dlane20_e_calls.c
        dlane20_e_sage.c
        dlane20_e_site.c
        dlane20_f_calls.c
        dlane20_f_sage.c
        dlane20_g_calls.c
        dlane20_g_live.c
        dlane20_g_select.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE20_IMPL)
endif()
