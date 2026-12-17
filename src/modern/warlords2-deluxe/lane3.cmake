# Deluxe Wave 1 lane 3: the map popups (643e), army list (77bb), city dialog (77f6) and map animations (7cd3).
# Keep source lists literal: dos_check's direct MSVC build reads them with a regex.
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE3_IMPL)
target_sources(warlords2_deluxe_objects PRIVATE
    dlane3_anim.c
    dlane3_calls.c
    dlane3_city.c
    dlane3_citytext.c
    dlane3_click.c
    dlane3_draw.c
    dlane3_draw2.c
    dlane3_event.c
    dlane3_info.c
    dlane3_list.c
    dlane3_popup.c)
