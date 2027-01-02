cmake_minimum_required(VERSION 3.20)
project(dbz_native_port VERSION 0.1.0 LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
option(DBZ_SANITIZE "Enable address and undefined behavior sanitizers" OFF)
option(DBZ_EXTENDED_TESTS "Enable longer ROM-dependent gameplay replay tests" OFF)
if(DBZ_SANITIZE AND NOT MSVC)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

option(DBZ_ENGINE_ONLY "Build the portable engine and its tests alone" OFF)
enable_testing()
add_library(dbz_engine STATIC
  src/rev1_battle.c src/story_assets.c
  src/engine/samples.c src/engine/effects.c src/engine/music.c src/engine/music_audio.c src/engine/synthesis.c
  src/engine/effect_audio.c src/engine/input.c src/engine/save.c src/engine/actors.c src/engine/random.c src/engine/graphics.c src/engine/effect_maps.c src/engine/backdrops.c src/engine/training_motion.c
  src/engine/interaction.c src/engine/story.c src/engine/scenes.c src/engine/dragon.c src/engine/transformation.c src/engine/chase.c src/engine/dialogue.c src/engine/conversations.c src/engine/messages.c src/engine/ending.c src/engine/title.c src/engine/recap.c src/engine/flyers.c src/engine/impact.c src/engine/landing.c src/engine/melee.c src/engine/names.c src/engine/shop.c src/engine/support.c src/engine/recovery.c src/engine/text.c src/engine/terrain.c src/engine/landscape.c src/engine/scenery.c src/engine/field_art.c src/engine/world.c
  src/engine/cast.c src/engine/residents.c src/engine/travel.c
  src/engine/movement.c src/engine/flight.c src/engine/radar.c
  src/engine/battle.c src/engine/encounter.c src/engine/party.c src/engine/combat.c src/engine/tactics.c src/engine/progression.c src/engine/growth.c
  src/engine/roster.c src/engine/techniques.c src/engine/profiles.c src/engine/sprites.c src/engine/battle_screen.c src/engine/portraits.c)
target_include_directories(dbz_engine PUBLIC src)
add_executable(test-engine tests/test_engine.c)
target_link_libraries(test-engine PRIVATE dbz_engine)
add_test(NAME engine_input COMMAND test-engine)
add_executable(test-effects tests/test_effects.c)
target_link_libraries(test-effects PRIVATE dbz_engine)
add_test(NAME engine_effects COMMAND test-effects)
add_executable(test-music tests/test_music.c)
target_link_libraries(test-music PRIVATE dbz_engine)
add_test(NAME engine_music COMMAND test-music)
add_executable(test-rules tests/test_rules.c)
target_link_libraries(test-rules PRIVATE dbz_engine)
add_test(NAME engine_rules COMMAND test-rules)
add_executable(test-terrain tests/test_terrain.c)
target_link_libraries(test-terrain PRIVATE dbz_engine)
add_test(NAME engine_terrain COMMAND test-terrain)
if(NOT EMSCRIPTEN)
  add_executable(dbz-samples src/sample_tool.c)
  target_link_libraries(dbz-samples PRIVATE dbz_engine)
  add_executable(test-samples tests/test_samples.c src/rom.c)
  target_link_libraries(test-samples PRIVATE dbz_engine)
  add_test(NAME engine_samples COMMAND test-samples)
  add_executable(dbz-portraits src/portrait_tool.c cartridge/compress.c)
  target_include_directories(dbz-portraits PRIVATE cartridge)
  target_link_libraries(dbz-portraits PRIVATE dbz_engine)
  add_test(NAME engine_flight_art COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=$<TARGET_FILE:dbz-portraits> -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/flight_art.cmake")
  add_executable(test-portraits tests/test_portraits.c cartridge/compress.c)
  target_include_directories(test-portraits PRIVATE cartridge)
  target_link_libraries(test-portraits PRIVATE dbz_engine)
  add_test(NAME engine_portraits COMMAND test-portraits
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/androids")
  add_executable(dbz-dialogue src/dialogue_preview.c src/rom.c src/dialogue_assets.c)
  target_link_libraries(dbz-dialogue PRIVATE dbz_engine)
  add_test(NAME engine_dialogue COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=$<TARGET_FILE:dbz-dialogue>
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/dialogue.cmake")
  add_executable(dbz-overworld src/overworld.c src/rom.c src/terrain_assets.c)
  target_link_libraries(dbz-overworld PRIVATE dbz_engine)
  add_test(NAME engine_backgrounds COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=$<TARGET_FILE:dbz-overworld>
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/landscapes.cmake")
  add_test(NAME earth_buildings COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=$<TARGET_FILE:dbz-overworld>
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/earth_buildings.cmake")
  add_executable(dbz-formation src/formation.c)
  target_link_libraries(dbz-formation PRIVATE dbz_engine)
endif()
add_executable(test-battle-rules tests/test_battle.c)
target_link_libraries(test-battle-rules PRIVATE dbz_engine)
add_test(NAME engine_battle COMMAND test-battle-rules)
add_executable(test-encounter tests/test_encounter.c)
target_link_libraries(test-encounter PRIVATE dbz_engine)
add_test(NAME engine_encounter COMMAND test-encounter)
set(FIELD_SOURCES src/field_audio.c src/field_game.c src/field_save.c src/field_ending.c src/field_opening.c src/field_battle.c src/field_render.c src/battle_assets.c
  src/terrain_assets.c src/dialogue_assets.c)
add_executable(test-field tests/test_field.c src/rom.c ${FIELD_SOURCES})
target_link_libraries(test-field PRIVATE dbz_engine)
add_test(NAME engine_field COMMAND test-field)
add_executable(test-field-audio tests/test_field_audio.c src/field_audio.c)
target_link_libraries(test-field-audio PRIVATE dbz_engine)
add_test(NAME engine_field_audio COMMAND test-field-audio)
set(DBZ_TEST_ROM "" CACHE FILEPATH "Local unmodified Japanese Rev 1 ROM used by differential tests")
if(NOT DBZ_TEST_ROM AND DEFINED ENV{DBZ_ROM})
  set(DBZ_TEST_ROM "$ENV{DBZ_ROM}")
endif()
if(NOT DBZ_TEST_ROM)
  set(DBZ_DEFAULT_ROM "${CMAKE_CURRENT_SOURCE_DIR}/Backup/Dragon Ball Z - Super Saiya Densetsu (Japan) (Rev 1).sfc")
  if(EXISTS "${DBZ_DEFAULT_ROM}")
    set(DBZ_TEST_ROM "${DBZ_DEFAULT_ROM}")
  endif()
endif()
if(NOT EMSCRIPTEN)
  add_executable(test-routes tests/test_routes.c src/rom.c src/terrain_assets.c
    src/dialogue_assets.c src/battle_assets.c)
  target_link_libraries(test-routes PRIVATE dbz_engine)
  add_test(NAME engine_routes COMMAND test-routes "${CMAKE_CURRENT_SOURCE_DIR}/tests/flight-event.inputs"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/victory.inputs" "${CMAKE_CURRENT_SOURCE_DIR}/tests/technique.inputs"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/follow-up.inputs" "${CMAKE_CURRENT_SOURCE_DIR}/tests/disable.inputs"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/escape.inputs")
endif()
option(DBZ_CARTRIDGE "Rebuild the Rev 1 image from source with cc65" OFF)
if(DBZ_CARTRIDGE)
  add_subdirectory(cartridge)
endif()
option(DBZ_FIELD_PLAYER "Build the standalone SDL field player" OFF)
option(DBZ_FIELD_WEB "Build a self-contained Earth route with Zig and Python" OFF)
if(DBZ_FIELD_WEB)
  find_program(ZIG_EXECUTABLE zig REQUIRED)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  get_target_property(ENGINE_SOURCES dbz_engine SOURCES)
  set(FIELD_WASM "${CMAKE_CURRENT_BINARY_DIR}/field.wasm")
  add_custom_target(dbz-field-web
    COMMAND "${ZIG_EXECUTABLE}" cc -target wasm32-wasi -mexec-model=reactor
      -O2 -g0 -std=c11 -Isrc -Wl,-z,stack-size=1048576
      -Wl,--export=field_title -Wl,--export=field_start -Wl,--export=field_step -Wl,--export=field_draw
      -Wl,--export=field_battery -Wl,--export=field_save -Wl,--export=field_save_finished -Wl,--export=field_load -Wl,--export=field_slot -Wl,--export=field_selection
      -Wl,--export=field_audio -Wl,--export=field_audio_frames -Wl,--export=field_location src/field_web.c ${FIELD_SOURCES} ${ENGINE_SOURCES}
      -o "${FIELD_WASM}"
    COMMAND "${Python3_EXECUTABLE}" tools/embed-field.py "${FIELD_WASM}"
      "${CMAKE_CURRENT_BINARY_DIR}/dbz-field.html"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
endif()
if(DBZ_FIELD_PLAYER)
  find_package(SDL2 CONFIG REQUIRED)
  add_executable(dbz-field src/field_main.c ${FIELD_SOURCES})
  target_link_libraries(dbz-field PRIVATE dbz_engine SDL2::SDL2)
  target_compile_definitions(dbz-field PRIVATE SDL_MAIN_HANDLED)
endif()
if(DBZ_ENGINE_ONLY)
  return()
endif()

set(LAKE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/lakesnes/snes)
add_library(lakesnes_cpu OBJECT ${LAKE}/cpu.c)
target_compile_definitions(lakesnes_cpu PRIVATE cpu_runOpcode=lakesnes_cpu_runOpcode)
file(GLOB LAKE_SOURCES CONFIGURE_DEPENDS ${LAKE}/*.c)
list(REMOVE_ITEM LAKE_SOURCES ${LAKE}/cpu.c)
set(DBZ_CORE_SOURCES
  src/battle_assets.c src/battle_check.c
  src/flight_check.c src/terrain_assets.c src/dialogue_assets.c
  src/terrain_check.c src/interaction_check.c
  src/actor_check.c src/native.c src/rom.c src/i18n.c
  src/text_script.c src/checkpoint.c src/menu_ext.c)
add_library(dbz_core STATIC ${LAKE_SOURCES} $<TARGET_OBJECTS:lakesnes_cpu> ${DBZ_CORE_SOURCES})
target_link_libraries(dbz_core PUBLIC dbz_engine)
target_include_directories(dbz_core PUBLIC src ${LAKE})
if(NOT MSVC)
  target_link_libraries(dbz_core PUBLIC m)
  set_source_files_properties(${DBZ_CORE_SOURCES} PROPERTIES
    COMPILE_OPTIONS "-Wall;-Wextra;-Werror")
endif()

if(EMSCRIPTEN)
  add_executable(dbz-port src/web_main.c)
  target_link_libraries(dbz-port PRIVATE dbz_core)
  target_compile_definitions(dbz-port PRIVATE SDL_MAIN_HANDLED)
  target_compile_options(dbz-port PRIVATE -Wall -Wextra -Werror "SHELL:-sUSE_SDL=2")
  set_target_properties(dbz-port PROPERTIES OUTPUT_NAME "dbz" SUFFIX ".js")
  target_link_options(dbz-port PRIVATE
    "SHELL:-sUSE_SDL=2"
    "SHELL:-sALLOW_MEMORY_GROWTH=1"
    "SHELL:-sINITIAL_MEMORY=67108864"
    "SHELL:-sSTACK_SIZE=1048576"
    "SHELL:-sFORCE_FILESYSTEM=1"
    "SHELL:-lidbfs.js"
    "SHELL:-sEXPORTED_FUNCTIONS=['_main','_malloc','_free','_dbz_web_load_rom','_dbz_web_load_prepared_rom','_dbz_web_expected_sha256','_dbz_web_set_button','_dbz_web_set_gesture_mask','_dbz_web_pulse_button','_dbz_web_set_turbo','_dbz_web_toggle_pause','_dbz_web_enter_lang_menu','_dbz_web_set_controls_mode','_dbz_web_get_controls_mode','_dbz_web_open_controls_menu','_dbz_web_canvas_tap','_dbz_web_skip_cutscene','_dbz_web_apply_opening_checkpoint','_dbz_i18n_set','_dbz_i18n_get']"
    "SHELL:-sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','UTF8ToString','HEAPU8','FS']"
    "SHELL:-sNO_EXIT_RUNTIME=1"
    "SHELL:-sENVIRONMENT=web"
    "SHELL:-sASSERTIONS=0"
  )
else()
  find_package(SDL2 CONFIG REQUIRED)
  add_executable(dbz-port src/main.c)
  target_link_libraries(dbz-port PRIVATE dbz_core SDL2::SDL2)
  target_compile_definitions(dbz-port PRIVATE SDL_MAIN_HANDLED)
  if(NOT MSVC)
    target_compile_options(dbz-port PRIVATE -Wall -Wextra -Werror)
  endif()
endif()
add_executable(test-native tests/test_native.c)
target_link_libraries(test-native PRIVATE dbz_core)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME progress_consistency COMMAND ${Python3_EXECUTABLE}
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/progress.py" --check-readme)
add_test(NAME progress_tool COMMAND ${Python3_EXECUTABLE}
  "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_progress.py")
if(DBZ_TEST_ROM AND EXISTS "${DBZ_TEST_ROM}")
  add_executable(test-title-rom tests/test_title_rom.c ${FIELD_SOURCES})
  target_link_libraries(test-title-rom PRIVATE dbz_core)
  add_test(NAME raditz_camera_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --raditz)
  add_test(NAME title_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}")
  add_test(NAME shop_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --shop)
  add_test(NAME namek_rescue_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --namek)
  add_test(NAME field_order_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --order)
  add_test(NAME field_speed_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --speed)
  add_test(NAME field_save_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --save-menu)
  add_test(NAME field_hand_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --hand)
  add_test(NAME field_stats_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --stats)
  add_test(NAME gravity_lesson_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --gravity)
  add_test(NAME snake_way_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --snake-way)
  add_test(NAME dragon_scene_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --dragons)
  add_test(NAME saiyan_arrival_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --arrival)
  add_test(NAME frieza_transformation_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --transformation)
  add_test(NAME ginyu_force_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --force)
  add_test(NAME recovery_wakeup_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --wake)
  add_test(NAME recovery_corridor_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --carry)
  add_test(NAME village_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --village)
  add_test(NAME capsule_launch_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --launch)
  add_test(NAME capsule_landing_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --landing)
  add_test(NAME first_voyage_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --voyage)
  add_test(NAME vegeta_retreat_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --retreat)
  add_test(NAME raditz_chapters_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --raditz-chapters)
  add_test(NAME aftermath_scene_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --aftermath)
  add_test(NAME wilderness_scene_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --wilderness)
  add_test(NAME lookout_scene_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --lookout)
  add_test(NAME pod_scene_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --pods)
  add_test(NAME ki_training_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}" --ki)
  add_test(NAME game_over_equivalence COMMAND test-title-rom "${DBZ_TEST_ROM}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/victory.inputs")
  add_executable(test-battle-rom tests/test_battle_rom.c)
  target_link_libraries(test-battle-rom PRIVATE dbz_core)
  add_test(NAME battle_setup_equivalence COMMAND test-battle-rom "${DBZ_TEST_ROM}")
  add_executable(test-terrain-rom tests/test_terrain_rom.c)
  target_link_libraries(test-terrain-rom PRIVATE dbz_core)
  add_test(NAME terrain_equivalence COMMAND test-terrain-rom "${DBZ_TEST_ROM}")
  add_executable(test-graphics-rom tests/test_graphics_rom.c)
  target_link_libraries(test-graphics-rom PRIVATE dbz_core)
  add_test(NAME graphics_equivalence COMMAND test-graphics-rom "${DBZ_TEST_ROM}")
  add_executable(test-actor-rom tests/test_actor_rom.c)
  target_link_libraries(test-actor-rom PRIVATE dbz_core)
  add_test(NAME actor_equivalence COMMAND test-actor-rom "${DBZ_TEST_ROM}")
  add_test(NAME native_equivalence COMMAND test-native "${DBZ_TEST_ROM}")
  add_test(NAME checkpoint_equivalence COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_checkpoint.py" $<TARGET_FILE:dbz-port> "${DBZ_TEST_ROM}")
  add_test(NAME scene_regression COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_scenes.py"
    --binary $<TARGET_FILE:dbz-port> --rom "${DBZ_TEST_ROM}")
  set_tests_properties(scene_regression PROPERTIES LABELS "scene;gameplay" TIMEOUT 600)
  if(DBZ_EXTENDED_TESTS)
    add_test(NAME escape_equivalence COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_scenes.py"
      --binary $<TARGET_FILE:dbz-port> --rom "${DBZ_TEST_ROM}" --only ja_escape)
    set_tests_properties(escape_equivalence PROPERTIES LABELS "extended;gameplay" TIMEOUT 300)
    add_test(NAME flight_equivalence COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_scenes.py"
      --binary $<TARGET_FILE:dbz-port> --rom "${DBZ_TEST_ROM}" --only ja_flight_event)
    set_tests_properties(flight_equivalence PROPERTIES LABELS "extended;gameplay" TIMEOUT 300)
    add_test(NAME follow_up_equivalence COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_scenes.py"
      --binary $<TARGET_FILE:dbz-port> --rom "${DBZ_TEST_ROM}" --only ja_follow_up)
    set_tests_properties(follow_up_equivalence PROPERTIES LABELS "extended;gameplay" TIMEOUT 300)
    add_test(NAME disable_equivalence COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_scenes.py"
      --binary $<TARGET_FILE:dbz-port> --rom "${DBZ_TEST_ROM}" --only ja_disable)
    set_tests_properties(disable_equivalence PROPERTIES LABELS "extended;gameplay" TIMEOUT 300)
    add_test(NAME technique_equivalence COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_scenes.py"
      --binary $<TARGET_FILE:dbz-port> --rom "${DBZ_TEST_ROM}" --only ja_technique)
    set_tests_properties(technique_equivalence PROPERTIES LABELS "extended;gameplay" TIMEOUT 300)
    add_test(NAME victory_equivalence COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/run_scenes.py"
      --binary $<TARGET_FILE:dbz-port> --rom "${DBZ_TEST_ROM}" --only ja_victory)
    set_tests_properties(victory_equivalence PROPERTIES LABELS "extended;gameplay" TIMEOUT 300)
    add_test(NAME battle_equivalence COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_battle.py" $<TARGET_FILE:dbz-port> "${DBZ_TEST_ROM}")
    set_tests_properties(battle_equivalence PROPERTIES LABELS "extended;gameplay" TIMEOUT 300)
  endif()
else()
  message(STATUS "DBZ_TEST_ROM not set; differential tests are omitted. Set DBZ_ROM or -DDBZ_TEST_ROM=/path/to/ROM and reconfigure.")
endif()
