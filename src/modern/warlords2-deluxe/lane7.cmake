# Deluxe Lane 7: SAGE zip archive (1f05), network command senders (1762) and SAGE animations (1c2a), W2.EXE
# 2.2.4. Included by CMakeLists.txt; dos_check reads the literal source lists below.
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE7_IMPL)
target_sources(warlords2_deluxe_objects PRIVATE
    dlane7_calls.c
    dlane7_net.c
    dlane7_net2.c
    dlane7_net3.c
    dlane7_net4.c
    dlane7_anim.c
    dlane7_zip.c)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane7_calls.c
        dlane7_net.c
        dlane7_net2.c
        dlane7_net3.c
        dlane7_net4.c
        dlane7_anim.c
        dlane7_zip.c)
endif()
