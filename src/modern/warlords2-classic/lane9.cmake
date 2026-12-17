# Lane 9 (closing Classic 1.02): 18a9:0896 the mouse pointer's shape (mouse_pointer.c, around the live
# w2c_mapClickModeModifiers), the CURRENT.SGN readers 540d:0000 and 540d:0103 (lane9b_*), and the block form of the
# computer hero's assault order 6087:0b75 (lane9c_*, compare library only). Included by CMakeLists.txt; dos_check
# reads the literal source lists below. Callees reached through W2C_CALL are hooked in the compare library.
target_sources(warlords2_classic_core PRIVATE mouse_pointer.c lane9b_calls.c lane9b_signpost_sgn.c lane9c_hero_assault.c)

if(TARGET warlords2_classic_compare)
    target_sources(warlords2_classic_compare PRIVATE mouse_pointer.c lane9b_calls.c lane9b_signpost_sgn.c lane9c_hero_assault.c)
endif()
