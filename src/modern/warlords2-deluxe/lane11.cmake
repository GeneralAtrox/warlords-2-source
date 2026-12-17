# Deluxe Wave 3 lane 11: thin adapters that call the live Deluxe 2.2.4 functions (zero added backlog).
target_sources(warlords2_deluxe_objects PRIVATE
    dlane11_calls.c
    dlane11a_fade.c
    dlane11a_file.c
    dlane11a_misc.c
    dlane11a_cycle.c
    dlane11b_victory.c
    dlane11b_plans.c
    dlane11b_army.c
    dlane11b_route.c
    dlane11b_order.c
    dlane11c_session.c
    dlane11d_hero.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE11_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane11_calls.c
        dlane11a_fade.c
        dlane11a_file.c
        dlane11a_misc.c
        dlane11a_cycle.c
        dlane11b_victory.c
        dlane11b_plans.c
        dlane11b_army.c
        dlane11b_route.c
        dlane11b_order.c
        dlane11c_session.c
        dlane11d_hero.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE11_IMPL)
endif()
