target_sources(warlords2_deluxe_objects PRIVATE
    dlane24_about.c
    dlane24_bonus.c
    dlane24_calls.c
    dlane24_group.c
    dlane24_heights.c
    dlane24_kills.c
    dlane24_panel.c
    dlane24_remap.c
    dlane24_shadow.c
    dlane24_sign.c
    dlane24_stack.c
    dlane24_strat_files.c
    dlane24_strat_items.c
    dlane24_strat_map.c
    dlane24_strat_parts.c
    dlane24_strat_vector.c
    dlane24_temple.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE24_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane24_about.c
        dlane24_bonus.c
        dlane24_calls.c
        dlane24_group.c
        dlane24_heights.c
        dlane24_kills.c
        dlane24_panel.c
        dlane24_remap.c
        dlane24_shadow.c
        dlane24_sign.c
        dlane24_stack.c
        dlane24_strat_files.c
        dlane24_strat_items.c
        dlane24_strat_map.c
        dlane24_strat_parts.c
        dlane24_strat_vector.c
        dlane24_temple.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE24_IMPL)
endif()
