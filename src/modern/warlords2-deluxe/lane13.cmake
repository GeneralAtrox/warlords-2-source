target_sources(warlords2_deluxe_objects PRIVATE
    dlane13_calls.c
    dlane13_conquest.c
    dlane13_legal.c
    dlane13_map.c
    dlane13_move.c
    dlane13_paint.c
    dlane13_production.c
    dlane13_temple.c
    dlane13_victory.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE13_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane13_calls.c
        dlane13_conquest.c
        dlane13_legal.c
        dlane13_map.c
        dlane13_move.c
        dlane13_paint.c
        dlane13_production.c
        dlane13_temple.c
        dlane13_victory.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE13_IMPL)
endif()
