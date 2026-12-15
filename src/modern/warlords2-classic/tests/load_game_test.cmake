# Headless Load Game: a saves folder with two used slots in SAVEINFO.DAT and
# slot 0 written as a save's first two blocks (a SCENARIO.DAT record and the
# scenario's 12001 bytes), then Alt+L and OK on the first row. Needs an
# install (INSTALL, or W2_CLASSIC_INSTALL at test time); skipped without one.
if(NOT INSTALL)
    set(INSTALL "$ENV{W2_CLASSIC_INSTALL}")
endif()
if(NOT EXISTS "${INSTALL}/DATA/SCENARIO.DAT" OR NOT EXISTS "${INSTALL}/TUTORIA/TUTORIA.SCN")
    message("No Warlords II Classic install: skipped.")
    cmake_language(EXIT 77)
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/DATA" "${WORK}/SAVE")
set(info "")
foreach(slot RANGE 9)
    if(slot EQUAL 0)
        string(APPEND info "109Tst_Save\r\n")
    elseif(slot EQUAL 3)
        string(APPEND info "109Other_Gm\r\n")
    else()
        string(APPEND info "009Not_Used\r\n")
    endif()
endforeach()
file(WRITE "${WORK}/DATA/SAVEINFO.DAT" "${info}")
file(DOWNLOAD "file://${INSTALL}/DATA/SCENARIO.DAT" "${WORK}/record.bin" RANGE_START 0 RANGE_END 83)
execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${WORK}/record.bin" "${INSTALL}/TUTORIA/TUTORIA.SCN"
                OUTPUT_FILE "${WORK}/SAVE/SAVE0.DAT" RESULT_VARIABLE rc)
file(SIZE "${WORK}/SAVE/SAVE0.DAT" size)
if(rc OR size LESS 12085)
    message(FATAL_ERROR "Could not build the test save (${size} bytes).")
endif()
execute_process(COMMAND "${WAR2}" "${INSTALL}" --headless --no-opening --seed 7 --saves "${WORK}"
                        --input "300:key alt+l;900:click 250 230"
                OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc TIMEOUT 120)
message("${out}${err}")
foreach(expect "Load Game lists 2 saved games: \"Tst Save\" \"Other Gm\"" "saved game 0 loaded: Tutorial \\(Tutoria\\)"
               "side 0 ")
    if(NOT out MATCHES "${expect}")
        message(FATAL_ERROR "Missing from the output: ${expect}")
    endif()
endforeach()
