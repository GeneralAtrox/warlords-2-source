target_sources(warlords2_deluxe_objects PRIVATE
    dlane6_key.c
    dlane6_palette.c
    dlane6_cursor.c
    dlane6_prim.c
    dlane6_area.c
    dlane6_list.c
    dlane6_menu.c
    dlane6_listdata.c
    dlane6_listdraw.c
    dlane6_popup.c
    dlane6_mouse.c
    dlane6_calls.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE6_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane6_key.c
        dlane6_palette.c
        dlane6_cursor.c
        dlane6_prim.c
        dlane6_area.c
        dlane6_list.c
        dlane6_menu.c
        dlane6_listdata.c
        dlane6_listdraw.c
        dlane6_popup.c
        dlane6_mouse.c
        dlane6_calls.c)
endif()
