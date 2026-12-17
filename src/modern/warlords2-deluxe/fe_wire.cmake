target_sources(w2dplay PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/w2dplay_scenario.c"
    "${CMAKE_CURRENT_LIST_DIR}/w2d_ai_only.c"
    "${CMAKE_CURRENT_LIST_DIR}/dlane_fe_backend.c"
    "${CMAKE_CURRENT_LIST_DIR}/dlane_fe_services.c"
    "${CMAKE_CURRENT_LIST_DIR}/dlane_fe_catalog.c"
    "${CMAKE_CURRENT_LIST_DIR}/dlane_fe_draw.c"
    "${CMAKE_CURRENT_LIST_DIR}/dlane_fe_flow.c"
    "${CMAKE_CURRENT_LIST_DIR}/dlane_fe_game.c")
target_compile_definitions(w2dplay PRIVATE W2D_NATIVE_FE)
target_link_libraries(w2dplay PRIVATE warlords2_common)
