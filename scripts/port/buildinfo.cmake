# One identity is shared by the embedded About screen and release metadata.
find_program(BUILDINFO_PYTHON NAMES python3 REQUIRED)
execute_process(COMMAND "${BUILDINFO_PYTHON}" "${SRC}/scripts/port/build_info.py"
    --root "${SRC}" --output "${OUT}" --architecture "${ARCH}" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "Could not stamp build provenance")
endif()
# The game's copy of WHATS_NEW.md (FORK-117, port/src/port_whats_new.c), beside
# the stamp. It is rewritten only when the list changes.
get_filename_component(generated "${OUT}" DIRECTORY)
execute_process(COMMAND "${BUILDINFO_PYTHON}" "${SRC}/scripts/port/whats_new.py"
    embed "${generated}/port_whats_new_data.h" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "Could not write the What's New list")
endif()
