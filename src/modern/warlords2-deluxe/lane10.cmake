target_sources(warlords2_deluxe_objects PRIVATE
    dlane10_catalog.c
    dlane10_merge.c
    dlane10_picker.c
    dlane10_phases.c
    dlane10_newscen.c
    dlane10_info.c
    dlane10_options.c
    dlane10_sides.c
    dlane10_setup.c
    dlane10_menus.c
    dlane10_startup.c
    dlane10_controls.c
    dlane10_names.c
    dlane10_water.c
    dlane10_index.c
    dlane10_sort.c
    dlane10_load.c
    dlane10_calls.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE10_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane10_catalog.c
        dlane10_merge.c
        dlane10_picker.c
        dlane10_phases.c
        dlane10_newscen.c
        dlane10_info.c
        dlane10_options.c
        dlane10_sides.c
        dlane10_setup.c
        dlane10_menus.c
        dlane10_startup.c
        dlane10_controls.c
        dlane10_names.c
        dlane10_water.c
        dlane10_index.c
        dlane10_sort.c
        dlane10_load.c
        dlane10_calls.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE10_IMPL)
endif()
