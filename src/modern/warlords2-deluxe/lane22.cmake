target_sources(warlords2_deluxe_objects PRIVATE
    dlane22_a_calls.c
    dlane22_a_chat.c
    dlane22_a_verify.c
    dlane22_b_calls.c
    dlane22_b_sound.c
    dlane22_b_voice.c
    dlane22_c_calls.c
    dlane22_c_dialog.c
    dlane22_c_host.c
    dlane22_c_player.c
    dlane22_d_calls.c
    dlane22_d_display.c
    dlane22_d_sync.c
    dlane22_d_victory.c
    dlane22_e_calls.c
    dlane22_e_herolst.c
    dlane22_e_items.c
    dlane22_e_picklist.c
    dlane22_f_calls.c
    dlane22_f_click.c
    dlane22_f_event.c
    dlane22_f_handlers.c
    dlane22_f_screen.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE22_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane22_a_calls.c
        dlane22_a_chat.c
        dlane22_a_verify.c
        dlane22_b_calls.c
        dlane22_b_sound.c
        dlane22_b_voice.c
        dlane22_c_calls.c
        dlane22_c_dialog.c
        dlane22_c_host.c
        dlane22_c_player.c
        dlane22_d_calls.c
        dlane22_d_display.c
        dlane22_d_sync.c
        dlane22_d_victory.c
        dlane22_e_calls.c
        dlane22_e_herolst.c
        dlane22_e_items.c
        dlane22_e_picklist.c
        dlane22_f_calls.c
        dlane22_f_click.c
        dlane22_f_event.c
        dlane22_f_handlers.c
        dlane22_f_screen.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE22_IMPL)
endif()
