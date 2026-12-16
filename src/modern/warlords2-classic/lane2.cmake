# Lane 2 (Gap 6): remaining Classic game rules - computer turn pipeline, AI rebuild, explore and quest
# orders, hero rules, army type table, strategic map markers. Literal lists: tools/dos_check build.py
# reads the compare list from this file.
target_sources(warlords2_classic_core PRIVATE army_type_stats.c strategic_markers.c hero_rules.c computer_turn_full.c computer_rebuild.c computer_explore_quest.c)
if(TARGET warlords2_classic_compare)
    target_sources(warlords2_classic_compare PRIVATE army_type_stats.c strategic_markers.c hero_rules.c computer_turn_full.c computer_rebuild.c computer_explore_quest.c lockstep_shim.c)
endif()

# Lane 2 entry points (in_game_lanes.h) are real from here on; the stub drops its Lane 2 group.
add_compile_definitions(W2C_LANE2_IMPL)
