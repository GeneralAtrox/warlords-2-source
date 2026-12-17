target_sources(warlords2_deluxe_objects PRIVATE
    dlane8_timer.c
    dlane8_palette.c
    dlane8_resource.c
    dlane8_prim.c
    dlane8_labels.c
    dlane8_edit.c
    dlane8_scroll.c
    dlane8_rect.c
    dlane8_pcx.c
    dlane8_refresh.c
    dlane8_screen.c
    dlane8_bar.c
    dlane8_video.c
    dlane8_text.c
    dlane8_strv.c
    dlane8_strings.c
    dlane8_region.c
    dlane8_archive.c
    dlane8_calls.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE8_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane8_timer.c
        dlane8_palette.c
        dlane8_resource.c
        dlane8_prim.c
        dlane8_labels.c
        dlane8_edit.c
        dlane8_scroll.c
        dlane8_rect.c
        dlane8_pcx.c
        dlane8_refresh.c
        dlane8_screen.c
        dlane8_bar.c
        dlane8_video.c
        dlane8_text.c
        dlane8_strv.c
        dlane8_strings.c
        dlane8_region.c
        dlane8_archive.c
        dlane8_calls.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE8_IMPL)
endif()
