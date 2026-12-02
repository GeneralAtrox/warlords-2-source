add_library(warlords2_classic_core STATIC path_cache.c movement.c search.c)
target_include_directories(warlords2_classic_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

if(BUILD_TESTING)
    add_executable(warlords2_classic_test tests/path_cache_test.c)
    target_link_libraries(warlords2_classic_test PRIVATE warlords2_classic_core)
    add_test(NAME warlords2_classic_path_cache COMMAND warlords2_classic_test)
    add_executable(warlords2_classic_movement_test tests/movement_test.c)
    target_link_libraries(warlords2_classic_movement_test PRIVATE warlords2_classic_core)
    add_test(NAME warlords2_classic_movement COMMAND warlords2_classic_movement_test)

    if(NOT CMAKE_CROSSCOMPILING)
        # ctypes loads the same source for the optional comparison against DOS.
        add_library(warlords2_classic_compare SHARED EXCLUDE_FROM_ALL path_cache.c movement.c search.c)
        set_target_properties(warlords2_classic_compare PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    endif()
endif()
