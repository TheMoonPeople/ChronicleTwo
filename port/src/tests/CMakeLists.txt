# darkchronicle_tests links the whole port and game so a test can exercise a replacement unit against the
# real game types. Each *_test.cpp holds GoogleTest cases; ctest runs one process per case, since the
# game's state is global.
include(FetchContent)
FetchContent_Declare(googletest
    URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.18.0
    URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    FIND_PACKAGE_ARGS 1.18.0 EXACT NAMES GTest)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

if(NOT CT_SANITIZERS STREQUAL "none")
    add_test(NAME Sanitizers.Runtime
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/cmake/test_sanitizers.py
            --compiler ${CMAKE_CXX_COMPILER} --sanitizers ${CT_SANITIZERS})
    set_tests_properties(Sanitizers.Runtime PROPERTIES TIMEOUT 90)
endif()

add_test(NAME PalettePaths.Check
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/check_palette_paths.py
        ${CMAKE_SOURCE_DIR}/port/src)
add_test(NAME NativeArchitecture.Check
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/native_architecture.py
        --root ${CMAKE_SOURCE_DIR} --build ${CMAKE_BINARY_DIR})

add_test(NAME MenuReplay.GeoramaReopen
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/menu_replay.py
        --exe $<TARGET_FILE:darkchronicle> --work ${CMAKE_BINARY_DIR}/menu-replays --case georama)
set_tests_properties(MenuReplay.GeoramaReopen PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 630 RUN_SERIAL TRUE LABELS "replay;gpu")
add_test(NAME MenuReplay.MonsterMenuTransform
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/menu_replay.py
        --exe $<TARGET_FILE:darkchronicle> --work ${CMAKE_BINARY_DIR}/menu-replays --case monster-menu)
set_tests_properties(MenuReplay.MonsterMenuTransform PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 630 RUN_SERIAL TRUE LABELS "replay;gpu")
add_test(NAME MenuReplay.MonsterMenuCancel
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/menu_replay.py
        --exe $<TARGET_FILE:darkchronicle> --work ${CMAKE_BINARY_DIR}/menu-replays --case monster-menu-cancel)
set_tests_properties(MenuReplay.MonsterMenuCancel PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 630 RUN_SERIAL TRUE LABELS "replay;gpu")
add_test(NAME MenuReplay.EquipBodyReload
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/menu_replay.py
        --exe $<TARGET_FILE:darkchronicle> --work ${CMAKE_BINARY_DIR}/menu-replays --case equip-dungeon)
set_tests_properties(MenuReplay.EquipBodyReload PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 630 RUN_SERIAL TRUE LABELS "replay;gpu")
add_test(NAME MenuReplay.WeaponViewExit
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/menu_replay.py
        --exe $<TARGET_FILE:darkchronicle> --work ${CMAKE_BINARY_DIR}/menu-replays --case weapon-view-dungeon)
set_tests_properties(MenuReplay.WeaponViewExit PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 630 RUN_SERIAL TRUE LABELS "replay;gpu")
add_test(NAME MenuReplay.TownSubMap
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/menu_replay.py
        --exe $<TARGET_FILE:darkchronicle> --work ${CMAKE_BINARY_DIR}/menu-replays --case town-sub-map)
set_tests_properties(MenuReplay.TownSubMap PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 630 RUN_SERIAL TRUE LABELS "replay;gpu")
foreach(case IN ITEMS town dungeon)
    add_test(NAME MenuReplay.QuickChange_${case}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/menu_replay.py
            --exe $<TARGET_FILE:darkchronicle> --work ${CMAKE_BINARY_DIR}/menu-replays --case quick-${case})
    set_tests_properties(MenuReplay.QuickChange_${case} PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 630 RUN_SERIAL TRUE LABELS "replay;gpu")
    add_test(NAME MenuReplay.PartyChange_${case}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/menu_replay.py
            --exe $<TARGET_FILE:darkchronicle> --work ${CMAKE_BINARY_DIR}/menu-replays --case party-${case})
    set_tests_properties(MenuReplay.PartyChange_${case} PROPERTIES
        SKIP_RETURN_CODE 77 TIMEOUT 630 RUN_SERIAL TRUE LABELS "replay;gpu")
endforeach()

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*_test.cpp)
add_executable(darkchronicle_tests ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp ${TEST_SOURCES})
if(WIN32)
    include(${KZ_ROOT}/cmake/KazarovWindowsRuntime.cmake)
    kz_windows_runtime_post_build(darkchronicle_tests)
endif()
# Decoder fixtures remain available in tests without linking proprietary texture decoding into the game.
target_sources(darkchronicle_tests PRIVATE ${KZ_ROOT}/src/cpp/gfx/tim2.cpp)
set_target_properties(darkchronicle_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
target_include_directories(darkchronicle_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/config_parity_test.cpp
    PROPERTIES INCLUDE_DIRECTORIES "${CT_STB_IMAGE_INCLUDE_DIR}")
set(LOCAL_LAYOUT_PROBES ${CMAKE_CURRENT_BINARY_DIR}/local_layout_probes.hpp)
add_custom_command(OUTPUT ${LOCAL_LAYOUT_PROBES}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/local_layout_probes.py
        ${CMAKE_SOURCE_DIR} ${LOCAL_LAYOUT_PROBES}
    DEPENDS ${CMAKE_SOURCE_DIR}/scripts/port/local_layout_probes.py
        ${CMAKE_SOURCE_DIR}/port/src/object/menu/menusys.cpp
    VERBATIM)
target_sources(darkchronicle_tests PRIVATE ${LOCAL_LAYOUT_PROBES})
target_include_directories(darkchronicle_tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
ct_link_game(darkchronicle_tests)
kz_port_tests(darkchronicle_tests)
target_link_libraries(darkchronicle_tests PRIVATE GTest::gtest nlohmann_json::nlohmann_json)
# The painters' geometry is checked against the numbers the fonts were fitted with.
target_compile_definitions(darkchronicle_tests PRIVATE
    CT_MESSAGE_FONT_PARAMETERS="${CMAKE_SOURCE_DIR}/scripts/font/message_font.json"
    CT_MENU_FONT_PARAMETERS="${CMAKE_SOURCE_DIR}/scripts/font/menu_font.json"
    CT_BOARD_FONT_PARAMETERS="${CMAKE_SOURCE_DIR}/scripts/font/board_font.json")

# The shipped message font: its grid and coverage, and, with Kosugi at hand, that the tools rebuild it
# byte for byte. Skips without the tools' Python packages (scripts/font/requirements.txt).
add_test(NAME MessageFont.Check COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/font/test_message_font.py)
# The shipped menu font: its characters and flared stems, and, with Libre Franklin at hand, that the tools
# rebuild it byte for byte; and the time board's font likewise.
add_test(NAME MenuFont.Check COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/font/test_menu_font.py)

# A case is a unit test: it finishes in milliseconds, and one that does not is cut off. The clock
# cases measure short sleeps, which the parallel gfx cases skew, so they run on their own. The cases that compile
# pipelines or create a device per case take longer than 5 s under a parallel run, on lavapipe and on Windows, so they get at least 30 s, or CT_TEST_TIMEOUT when it is larger.
# Cases that need a Vulkan device carry the gpu label: hosted runners have none and exclude them with -LE gpu.
set(CT_TEST_TIMEOUT 5 CACHE STRING "Seconds a test case may run before it is cut off")
set(CT_GPU_SLOW_TIMEOUT 30 CACHE STRING "Seconds a case in CT_GPU_SLOW_TESTS may run before it is cut off")
if(CT_TEST_TIMEOUT GREATER CT_GPU_SLOW_TIMEOUT)
    set(CT_GPU_SLOW_TIMEOUT ${CT_TEST_TIMEOUT})
endif()
# These cases share renderer suites but only inspect CPU data and must run on hosted CI.
set(CT_CPU_TESTS
    GameplayTimingSites.*
    GameplayTimingChapter.*
    MgVisual.FaceMeshListAndStrip
    MglibProjection.DepthRoundTrip
    ScreenEffect.DepthOfFieldLevelSizesFollowRetailCascade
    Vu1Prog0Shader.MirrorWordVectors
    GfxMeshDc2.MeshConstantsKeepChroniclesSize)
set(CT_GPU_SLOW_TESTS
    CameraFixedMouseGpu.*
    FontPortGpu.*
    Vu1Prog0Shader.*
    GfxGpu*.*
    */GfxGpu*.*
    MgTextureGpu.*
    MenuIconGpu.*
    MgTanimeGpu.*
    NativeRenderState.*
    PersistentMesh.*
    GfxMisc.PipelineCache
    MovieGlue.ThirtyFramesOfL5LogoThroughTheMovieTexture
    MovieTextureGpu.*)
set(CT_GPU_TESTS
    TargetPresentation.*
    PickupPresentation.RetailEmissionsTagCoinsAbsAndFloatingItems
    HealingPresentation.*
    DamagePresentation.RetailDamageInterpolatesProjectedBounceAndOpacity
    DamagePresentation.Score2InterpolatesAndReusedSlotsStayNewest
    DamagePresentation.SpriteHealClippingAndPause
    DamagePresentation.RealAtlasProjectedEndpoints
    QuickChangeBannerPresentation.*
    MglibAspect.*
    MglibPresent.*
    MglibSeam.*
    MgVisual.*
    ScreenEffect.*
    MgShadow.*
    Water.*
    MglibFrame.*
    MglibState.*
    MglibProjection.*
    MglibFrameDeathTest.*
    Photo.*
    MgDrawPrimRender.*
    MenuDrawGrab.*
    GfxMisc.*
    */GfxColorWriteMask.*
    GfxCachedTarget.*
    GfxTim2.UploadRgbaAndIndexed
    GfxValidation.DeliberateMisuseIsCaught)
list(JOIN CT_GPU_SLOW_TESTS ":" CT_GPU_SLOW_FILTER)
list(JOIN CT_GPU_TESTS ":" CT_GPU_FILTER)
list(JOIN CT_CPU_TESTS ":" CT_CPU_FILTER)
set(CT_CONFIG_PARITY_FILTER "NativeConfigParity.*")
set(CT_CORPUS_FILTER "NativeSubtitles.MatchesEveryOfflineSubtitleChapter:MovieGlue.L5LogoPlaysOnTheClockWithItsSoundtrack:SoundRealData.PublishedBanksAndSequencesLoad")
set(CT_CORPUS_TIMEOUT 120)
if(CT_TEST_TIMEOUT GREATER CT_CORPUS_TIMEOUT)
    set(CT_CORPUS_TIMEOUT ${CT_TEST_TIMEOUT})
endif()
# The original configuration corpus also compares every embedded texture mip and variant.
set(CT_CONFIG_PARITY_TIMEOUT 600)
if(CT_TEST_TIMEOUT GREATER CT_CONFIG_PARITY_TIMEOUT)
    set(CT_CONFIG_PARITY_TIMEOUT ${CT_TEST_TIMEOUT})
endif()

# Catch direct device helpers and renderer-owning fixtures in new test suites at configure time.
execute_process(COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/port/gpu_test_labels.py
    ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/tools/kazarov/src/cpp/tests
    --filters ${CT_GPU_FILTER}:${CT_GPU_SLOW_FILTER}
    --cpu-filters ${CT_CPU_FILTER}
    RESULT_VARIABLE gpu_label_result OUTPUT_VARIABLE gpu_label_output ERROR_VARIABLE gpu_label_error)
if(NOT gpu_label_result EQUAL 0)
    message(FATAL_ERROR "${gpu_label_output}${gpu_label_error}")
endif()
# Listing the cases runs the binary's static initialisers, which can outlast CMake's 5 second default on a
# loaded CI runner.
gtest_discover_tests(darkchronicle_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
    TEST_FILTER -PlatformClock.*:${CT_GPU_FILTER}:${CT_GPU_SLOW_FILTER}:${CT_CPU_FILTER}:${CT_CORPUS_FILTER}:${CT_CONFIG_PARITY_FILTER}
    PROPERTIES TIMEOUT ${CT_TEST_TIMEOUT})
gtest_discover_tests(darkchronicle_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
    TEST_FILTER PlatformClock.*
    PROPERTIES TIMEOUT ${CT_TEST_TIMEOUT} RUN_SERIAL TRUE)
gtest_discover_tests(darkchronicle_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
    TEST_FILTER ${CT_CORPUS_FILTER}
    PROPERTIES TIMEOUT ${CT_CORPUS_TIMEOUT} RUN_SERIAL TRUE LABELS "cpu;corpus")
gtest_discover_tests(darkchronicle_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
    TEST_FILTER ${CT_CONFIG_PARITY_FILTER}
    PROPERTIES TIMEOUT ${CT_CONFIG_PARITY_TIMEOUT} RUN_SERIAL TRUE LABELS "cpu;corpus")
gtest_discover_tests(darkchronicle_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
    TEST_FILTER ${CT_CPU_FILTER}
    PROPERTIES TIMEOUT ${CT_TEST_TIMEOUT} LABELS cpu)

gtest_discover_tests(darkchronicle_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
    TEST_FILTER ${CT_GPU_FILTER}-${CT_GPU_SLOW_FILTER}:${CT_CPU_FILTER}
    PROPERTIES TIMEOUT ${CT_TEST_TIMEOUT} LABELS gpu RESOURCE_LOCK renderer FIXTURES_REQUIRED gpu_pipeline_cache)
gtest_discover_tests(darkchronicle_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
    TEST_FILTER ${CT_GPU_SLOW_FILTER}-${CT_CPU_FILTER}
    PROPERTIES TIMEOUT ${CT_GPU_SLOW_TIMEOUT} LABELS gpu RESOURCE_LOCK renderer FIXTURES_REQUIRED gpu_pipeline_cache)

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    # Keep precise shader math scoped to the byte-for-byte comparisons that need it.
    set(metal_test_settings "${CMAKE_CURRENT_BINARY_DIR}/metal_test_settings.cmake")
    file(WRITE "${metal_test_settings}" [=[
if(NOT DEFINED ENV{MVK_CONFIG_FAST_MATH_ENABLED})
    set_tests_properties(
        GfxMisc.TexaNonblackSpecializationPreservesFilteredAlphaAndBlackUpdates
        GfxGpuMeshDc2.Prog0Mode1FogMatchesGenericRendererForCrossingsAndFreshThresholds
        GfxGpuMeshDc2.Prog0SharedRgbPreservesPixelsAndGuardedFallback
        PROPERTIES ENVIRONMENT "MVK_CONFIG_FAST_MATH_ENABLED=0")
endif()
]=])
    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES "${metal_test_settings}")
endif()

add_dependencies(darkchronicle_tests darkchronicle)
# ctest reports a process that dies by abort() as failed even when PASS_REGULAR_EXPRESSION matches its
# output, so the executable runs under a script that checks the run and the file it writes, and the regex
# judges the script's verdict. Its shader compile loads the CPU, so it runs alone with the clock cases.
# The smoke fixture is coherent empty publisher output at the pinned data version, so the run
# passes the first-run data check and stays in the logo fade without game data.
set(SMOKE_SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/smoke_headless.cmake)
file(WRITE ${SMOKE_SCRIPT} [=[
include("${EMPTY_DATA_FIXTURE}")
ct_empty_data_fixture("${ROOT}" "${DATA_VERSION_SOURCE}")
file(MAKE_DIRECTORY "$ENV{DC2_SAVE}")
file(REMOVE "$ENV{DC2_SAVE}/smoke.png")
execute_process(COMMAND "${EXE}" --headless --offscreen --frames 3 --screenshot "$ENV{DC2_SAVE}/smoke.png"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
set(log "${out}${err}")
message("${log}")
set(png "$ENV{DC2_SAVE}/smoke.png")
set(sig "")
if(EXISTS "${png}")
    file(READ "${png}" sig LIMIT 8 HEX)
endif()
string(FIND "${log}" "dataread: indexed " index_at)
string(FIND "${log}" "mglib: frame 3 written to" frame_at)
if(rc EQUAL 0 AND index_at GREATER -1 AND frame_at GREATER -1 AND sig STREQUAL "89504e470d0a1a0a")
    message("SMOKE_OK")
endif()
]=])
add_test(NAME Smoke.HeadlessFramesScreenshot
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:darkchronicle>
        -DROOT=${CMAKE_BINARY_DIR}/smoke-fixture
        -DEMPTY_DATA_FIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/cmake/empty_data.cmake
        -DDATA_VERSION_SOURCE=${KZ_ROOT}/data_version.json -P ${SMOKE_SCRIPT})
set_tests_properties(Smoke.HeadlessFramesScreenshot PROPERTIES
    PASS_REGULAR_EXPRESSION "SMOKE_OK"
    ENVIRONMENT "DC2_SAVE=${CMAKE_BINARY_DIR}/smoke-fixture/save;DC2_DATA=${CMAKE_BINARY_DIR}/smoke-fixture/data"
    TIMEOUT 120 RUN_SERIAL TRUE LABELS gpu)

file(GLOB ct_stream_cmake CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cmake/*.cmake)
foreach(f IN LISTS ct_stream_cmake)
    include(${f})
endforeach()

add_test(NAME Gpu.PipelineWarmup
    COMMAND darkchronicle_tests
        --gtest_fail_if_no_test_selected
        "--gtest_filter=GfxGpuMeshDc2.PipelinesOnlyWhenAsked:DynamicMask/GfxGpuColorWriteMask.DepthOnlyDrawsKeepTheirDepthAndLeaveColourAlone/0")
set_tests_properties(Gpu.PipelineWarmup PROPERTIES
    FIXTURES_SETUP gpu_pipeline_cache TIMEOUT 600 RUN_SERIAL TRUE LABELS gpu RESOURCE_LOCK renderer
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")
get_property(ct_registered_tests DIRECTORY PROPERTY TESTS)
foreach(test IN LISTS ct_registered_tests)
    get_test_property(${test} LABELS labels)
    if("gpu" IN_LIST labels AND NOT test STREQUAL "Gpu.PipelineWarmup")
        set_property(TEST ${test} APPEND PROPERTY FIXTURES_REQUIRED gpu_pipeline_cache)
    endif()
endforeach()
