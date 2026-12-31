# The module that mods_test.cpp puts into a datapack. It knows the game through mod_api.h alone.
add_library(ct_mod_fixture MODULE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mod_fixture.cpp)
target_include_directories(ct_mod_fixture PRIVATE ${CMAKE_SOURCE_DIR}/port/include)
target_compile_options(ct_mod_fixture PRIVATE ${CT_WARNINGS})
add_dependencies(darkchronicle_tests ct_mod_fixture)
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/mods_test.cpp
    PROPERTIES COMPILE_DEFINITIONS "CT_MOD_FIXTURE=\"$<TARGET_FILE:ct_mod_fixture>\"")

# A pack that ends the game is named by the report and by the record the next launch reads.
set(ct_pack_crash_script ${CMAKE_CURRENT_BINARY_DIR}/pack_crash_test.cmake)
file(WRITE ${ct_pack_crash_script} [=[
file(REMOVE_RECURSE "${ROOT}")
include("${EMPTY_DATA_FIXTURE}")
ct_empty_data_fixture("${ROOT}" "${DATA_VERSION_SOURCE}")
file(WRITE "${ROOT}/datapacks/datapacks.json" [[{"schema_version":1,"load_order":["Broken"],"native":["Broken"]}]])
file(WRITE "${ROOT}/datapacks/Broken/datapack.json" [[{"schema_version":1,"module":"broken.dll"}]])
file(COPY_FILE "${FIXTURE}" "${ROOT}/datapacks/Broken/broken.dll")
execute_process(COMMAND "${EXE}" --headless --data "${ROOT}/data" --save "${ROOT}/save"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
file(GLOB report "${ROOT}/save/crashes/*/report.txt")
if(NOT report)
    message(FATAL_ERROR "no report\nexit: ${rc}\n${out}${err}")
endif()
file(READ "${report}" text)
file(READ "${ROOT}/save/crashes/last_crash.json" last)
string(JSON pack GET "${last}" pack)
if(NOT pack STREQUAL "broken" OR NOT text MATCHES "\nmod: +broken\n" OR NOT text MATCHES "\nhook: +game.ready\n")
    message(FATAL_ERROR "the pack is not named\n${last}\n${text}")
endif()
message("CRASH_TEST_OK")
]=])
add_test(NAME Crash.pack
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:darkchronicle> -DROOT=${CMAKE_BINARY_DIR}/crash-test/pack
        -DFIXTURE=$<TARGET_FILE:ct_mod_fixture> -DEMPTY_DATA_FIXTURE=${CMAKE_CURRENT_LIST_DIR}/empty_data.cmake
        -DDATA_VERSION_SOURCE=${KZ_ROOT}/data_version.json -P ${ct_pack_crash_script})
set_tests_properties(Crash.pack PROPERTIES PASS_REGULAR_EXPRESSION "CRASH_TEST_OK" TIMEOUT 90
    ENVIRONMENT "DC2_CRASH_TEST=;CT_MOD_FIXTURE_CRASH=1")
