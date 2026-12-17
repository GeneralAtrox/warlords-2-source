target_sources(warlords2_deluxe_objects PRIVATE
    dlane25_a_calls.c
    dlane25_a_dialog.c
    dlane25_a_draw.c
    dlane25_b_calls.c
    dlane25_b_overview.c
    dlane25_c_calls.c
    dlane25_c_scroll.c
    dlane25_c_view.c
    dlane25_d_calls.c
    dlane25_d_hidden.c
    dlane25_d_sprites.c
    dlane25_e_calls.c
    dlane25_e_fog.c
    dlane25_e_seen.c
    dlane25_f_calls.c
    dlane25_f_handlers.c
    dlane25_f_message.c
    dlane25_f_place.c
    dlane25_f_stream.c
    dlane25_g_calls.c
    dlane25_g_layout.c
    dlane25_g_pages.c
    dlane25_g_reader.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE25_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane25_a_calls.c
        dlane25_a_dialog.c
        dlane25_a_draw.c
        dlane25_b_calls.c
        dlane25_b_overview.c
        dlane25_c_calls.c
        dlane25_c_scroll.c
        dlane25_c_view.c
        dlane25_d_calls.c
        dlane25_d_hidden.c
        dlane25_d_sprites.c
        dlane25_e_calls.c
        dlane25_e_fog.c
        dlane25_e_seen.c
        dlane25_f_calls.c
        dlane25_f_handlers.c
        dlane25_f_message.c
        dlane25_f_place.c
        dlane25_f_stream.c
        dlane25_g_calls.c
        dlane25_g_layout.c
        dlane25_g_pages.c
        dlane25_g_reader.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE25_IMPL)
endif()
