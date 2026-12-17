target_sources(warlords2_deluxe_objects PRIVATE
    dlane2_state.c
    dlane2_buttons.c
    dlane2_blit.c
    dlane2_view.c
    dlane2_cpu.c
    dlane2_system.c
    dlane2_paths.c
    dlane2_records.c
    dlane2_draw.c
    dlane2_disc.c
    dlane2_directory.c
    dlane2_cursor.c
    dlane2_load.c
    dlane2_boot.c
    dlane2_calls.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE2_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
    dlane2_state.c
        dlane2_buttons.c
        dlane2_blit.c
        dlane2_view.c
        dlane2_cpu.c
        dlane2_system.c
        dlane2_paths.c
        dlane2_records.c
        dlane2_draw.c
        dlane2_disc.c
        dlane2_directory.c
        dlane2_cursor.c
        dlane2_load.c
        dlane2_boot.c
        dlane2_calls.c)
endif()
