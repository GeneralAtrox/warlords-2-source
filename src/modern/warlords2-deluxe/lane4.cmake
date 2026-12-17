# Deluxe Lane 4: SAGE sound (1a7f) and files (1f05), W2.EXE 2.2.4. Included by CMakeLists.txt; dos_check reads
# the literal source list below.
target_compile_definitions(warlords2_deluxe_objects PRIVATE W2D_LANE4_IMPL)
target_sources(warlords2_deluxe_objects PRIVATE dlane4_calls.c dlane4_sound.c dlane4_sound2.c dlane4_sound3.c dlane4_file.c dlane4_file2.c dlane4_file3.c)
