# Lane 4 (Gaps 7B, 8, 9): heroes, sites, quests, diplomacy, reports, history, sound cues and saved games.
# Included by CMakeLists.txt; dos_check reads the literal source lists below.
add_compile_definitions(W2C_LANE4_IMPL)

target_sources(warlords2_classic_core PRIVATE lane4_calls.c lane4_entries.c sound_cues.c advisor_speech.c dialog_stock_ops.c diplomacy_dialogs.c doc_markup.c hero_dialogs.c history_file_events.c history_graph_dialog.c ingame_sides_blocks.c items_report_dialog.c menu_bar_ops.c quest_dialogs.c reports_chart_dialog.c reports_scroll_dialog.c ruin_encounter_dialog.c sage_dialog.c save_game_dialog.c save_game_writer.c save_map_resign_dialog.c setup_callbacks.c sound_cue_blocks.c start_chooser_ops.c triumphs_dialog.c ui_button_ops.c ui_key_dispatch.c)
# The native side of the original calls: files, sound and the running game. The compare library has the
# checker's hooks in their place.
target_sources(warlords2_classic_core PRIVATE lane4_files.c sound_natives.c)

if(TARGET warlords2_classic_game)
    target_sources(warlords2_classic_game PRIVATE sound_device.c game_save.c)
endif()

if(TARGET warlords2_classic_compare)
    target_sources(warlords2_classic_compare PRIVATE lane4_calls.c lane4_entries.c sound_cues.c advisor_speech.c dialog_stock_ops.c diplomacy_dialogs.c doc_markup.c hero_dialogs.c history_file_events.c history_graph_dialog.c ingame_sides_blocks.c items_report_dialog.c menu_bar_ops.c quest_dialogs.c reports_chart_dialog.c reports_scroll_dialog.c ruin_encounter_dialog.c sage_dialog.c save_game_dialog.c save_game_writer.c save_map_resign_dialog.c setup_callbacks.c sound_cue_blocks.c start_chooser_ops.c triumphs_dialog.c ui_button_ops.c ui_key_dispatch.c)
endif()
