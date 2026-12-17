# Deluxe Wave 1 lane 1: the round 7 block-form adapters (pilot_da*, pilot_db*, pilot_dc*) and dlane1_* files.
# Keep source lists literal: dos_check's direct MSVC build reads them with a regex.
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE1_IMPL)
target_sources(warlords2_deluxe_objects PRIVATE pilot_da.c pilot_da2.c pilot_da3.c pilot_db.c pilot_db2.c pilot_dc.c pilot_dc2.c)
