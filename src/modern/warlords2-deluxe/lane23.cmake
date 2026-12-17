target_sources(warlords2_deluxe_objects PRIVATE
    dlane23_a_calls.c
    dlane23_a_menu.c
    dlane23_a_screen.c
    dlane23_b_buttons.c
    dlane23_b_calls.c
    dlane23_b_end.c
    dlane23_b_message.c
    dlane23_c_calls.c
    dlane23_c_map.c
    dlane23_d_calls.c
    dlane23_d_chooser.c
    dlane23_d_options.c
    dlane23_e_art.c
    dlane23_e_calls.c
    dlane23_e_pictures.c
    dlane23_f_calls.c
    dlane23_f_dialog.c
    dlane23_f_values.c
    dlane23_g_calls.c
    dlane23_g_resign.c
    dlane23_g_sack.c
    dlane23_h_calls.c
    dlane23_h_progress.c
    dlane23_h_signpost.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE23_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane23_a_calls.c
        dlane23_a_menu.c
        dlane23_a_screen.c
        dlane23_b_buttons.c
        dlane23_b_calls.c
        dlane23_b_end.c
        dlane23_b_message.c
        dlane23_c_calls.c
        dlane23_c_map.c
        dlane23_d_calls.c
        dlane23_d_chooser.c
        dlane23_d_options.c
        dlane23_e_art.c
        dlane23_e_calls.c
        dlane23_e_pictures.c
        dlane23_f_calls.c
        dlane23_f_dialog.c
        dlane23_f_values.c
        dlane23_g_calls.c
        dlane23_g_resign.c
        dlane23_g_sack.c
        dlane23_h_calls.c
        dlane23_h_progress.c
        dlane23_h_signpost.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE23_IMPL)
endif()
