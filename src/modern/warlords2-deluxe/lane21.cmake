target_sources(warlords2_deluxe_objects PRIVATE
    dlane21_animation.c
    dlane21_comm.c
    dlane21_flic.c
    dlane21_options.c
    dlane21_files.c
    dlane21_files2.c
    dlane21_dialog.c
    dlane21_help.c
    dlane21_network.c
    dlane21_calls1.c
    dlane21_calls2.c
    dlane21_calls3.c
    dlane21_calls4.c
    dlane21_calls5.c)
if(TARGET warlords2_deluxe_probe)
    target_sources(warlords2_deluxe_probe PRIVATE
        dlane21_animation.c
        dlane21_comm.c
        dlane21_flic.c
        dlane21_options.c
        dlane21_files.c
        dlane21_files2.c
        dlane21_dialog.c
        dlane21_help.c
        dlane21_network.c
        dlane21_calls1.c
        dlane21_calls2.c
        dlane21_calls3.c
        dlane21_calls4.c
        dlane21_calls5.c)
endif()
