# Lane 8 (Wave 2): front-end/UI kit, signposts, raze, disband, city capture, map animation, turn
# announcements, help files and debug dialogs. Included by CMakeLists.txt; dos_check reads the literal
# source lists below. Callees reached through W2C_CALL are hooked in the compare library.
add_compile_definitions(W2C_LANE8_IMPL)

target_sources(warlords2_classic_core PRIVATE lane8_a_calls.c lane8_a_signpost.c lane8_a_raze.c lane8_a_stack.c lane8_b_calls.c lane8_b_capture.c lane8_b_panels.c lane8_c_anim.c lane8_c_move.c lane8_c_turn.c lane8_d_calls.c lane8_d_buttons.c lane8_d_buttons_b.c lane8_d_help.c lane8_d_loop.c lane8_e_calls.c lane8_e_debug_text.c lane8_e_map_mouse.c)

if(TARGET warlords2_classic_compare)
    target_sources(warlords2_classic_compare PRIVATE lane8_a_calls.c lane8_a_signpost.c lane8_a_raze.c lane8_a_stack.c lane8_b_calls.c lane8_b_capture.c lane8_b_panels.c lane8_c_anim.c lane8_c_move.c lane8_c_turn.c lane8_d_calls.c lane8_d_buttons.c lane8_d_buttons_b.c lane8_d_help.c lane8_d_loop.c lane8_e_calls.c lane8_e_debug_text.c lane8_e_map_mouse.c)
endif()
