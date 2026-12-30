# The module that mod_host_test.cpp puts into a datapack. It knows the game through mod_api.h alone.
add_library(ct_mod_fixture MODULE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mod_fixture.cpp)
target_include_directories(ct_mod_fixture PRIVATE ${CMAKE_SOURCE_DIR}/port/include)
target_compile_options(ct_mod_fixture PRIVATE ${CT_WARNINGS})
add_dependencies(darkchronicle_tests ct_mod_fixture)
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/mod_host_test.cpp
    PROPERTIES COMPILE_DEFINITIONS "CT_MOD_FIXTURE=\"$<TARGET_FILE:ct_mod_fixture>\"")
