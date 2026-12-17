target_sources(warlords2_deluxe_objects PRIVATE
    dlane5_buttons.c
    dlane5_events.c
    dlane5_icons.c
    dlane5_font.c
    dlane5_text.c
    dlane5_dialog.c
    dlane5_calls.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE5_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane5_buttons.c
        dlane5_events.c
        dlane5_icons.c
        dlane5_font.c
        dlane5_text.c
        dlane5_dialog.c
        dlane5_calls.c)
endif()
