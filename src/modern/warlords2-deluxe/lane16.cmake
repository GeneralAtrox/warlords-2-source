target_sources(warlords2_deluxe_objects PRIVATE
    dlane16_calls.c
    dlane16_coast.c
    dlane16_dialog.c
    dlane16_geometry.c
    dlane16_geomorph.c
    dlane16_hills.c
    dlane16_options.c
    dlane16_ridges.c
    dlane16_roads.c
    dlane16_smooth.c
    dlane16_woods.c
    dlane16_world.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE16_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane16_calls.c
        dlane16_coast.c
        dlane16_dialog.c
        dlane16_geometry.c
        dlane16_geomorph.c
        dlane16_hills.c
        dlane16_options.c
        dlane16_ridges.c
        dlane16_roads.c
        dlane16_smooth.c
        dlane16_woods.c
        dlane16_world.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE16_IMPL)
endif()
