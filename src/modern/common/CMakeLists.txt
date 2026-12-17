# The platform layer shared by Classic and Deluxe.
add_library(warlords2_common STATIC w2_screen.c w2_screen_media.c w2_music.c)
target_include_directories(warlords2_common PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_link_libraries(warlords2_common PUBLIC user32 gdi32 winmm)
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/lane4_common.cmake" OPTIONAL)

# The Deluxe target is created after the platform layer.
if(WIN32)
    cmake_language(DEFER DIRECTORY "${PROJECT_SOURCE_DIR}" CALL include
                   "${PROJECT_SOURCE_DIR}/src/modern/warlords2-deluxe/fe_wire.cmake")
endif()
