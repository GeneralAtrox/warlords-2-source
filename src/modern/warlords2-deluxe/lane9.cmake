target_sources(warlords2_deluxe_objects PRIVATE
    dlane9_menu.c
    dlane9_combat.c
    dlane9_frpt.c
    dlane9_frpt2.c
    dlane9_rptevt.c
    dlane9_history.c
    dlane9_eventtext.c
    dlane9_report.c
    dlane9_report2.c
    dlane9_herolst.c
    dlane9_calls.c)
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE9_IMPL)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane9_menu.c
        dlane9_combat.c
        dlane9_frpt.c
        dlane9_frpt2.c
        dlane9_rptevt.c
        dlane9_history.c
        dlane9_eventtext.c
        dlane9_report.c
        dlane9_report2.c
        dlane9_herolst.c
        dlane9_calls.c)
    target_compile_definitions(warlords2_deluxe_probe PRIVATE W2D_LANE9_IMPL)
endif()
