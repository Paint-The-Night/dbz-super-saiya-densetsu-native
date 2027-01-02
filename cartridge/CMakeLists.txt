find_program(CA65 ca65 REQUIRED)
find_program(LD65 ld65 REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
if(DBZ_TEST_ROM AND NOT EXISTS "${DBZ_TEST_ROM}")
  message(FATAL_ERROR "Cannot find the requested Rev 1 comparison image")
endif()

add_executable(dbz-rebuild build.c audio.c art.c nimbus.c title.c flyers.c effect_maps.c training_motion.c melee.c techniques.c special_moves.c battle_scenes.c story.c names.c messages.c menus.c conversations.c travel.c cast.c field_art.c landscape.c portraits.c compress.c ../src/rom.c)
target_link_libraries(dbz-rebuild PRIVATE dbz_engine)
add_custom_command(OUTPUT driver.s
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/spc/assemble.py"
          "${CMAKE_CURRENT_SOURCE_DIR}/spc/driver.spc" driver.s
  DEPENDS spc/assemble.py spc/driver.spc VERBATIM)
add_custom_command(OUTPUT sections.bin
  COMMAND "${CA65}" "${CMAKE_CURRENT_SOURCE_DIR}/startup.s" -o startup.o
  COMMAND "${CA65}" "${CMAKE_CURRENT_SOURCE_DIR}/launch.s" -o launch.o
  COMMAND "${CA65}" driver.s -o driver.o
  COMMAND "${LD65}" -C "${CMAKE_CURRENT_SOURCE_DIR}/rev1.cfg" -o sections.bin startup.o launch.o driver.o
  DEPENDS driver.s startup.s launch.s prologue.s saiyan_arrival.s wishes.s namek_village.s force.s recovery_ship.s namek_wishes.s snake_way.s field_load.s flight_plane.s sound.s flight_scenes.s scene_setup.s card_offer.s namek.s title.s ending.s chase.s graphics.s player.s camera.s display.s effect_sprites.s hand.s battle_commands.s enemy_setup.s menu.s status.s radar.s recovery.s porunga.s text.s training.s debug.s ape.s action_cast.s population.s field_events.s namek_scenes.s walker_event.s room_entry.s raditz.s techniques.s reactions.s battle_effects.s battle_palettes.s battle_scroll.s transformation.s battle_windows.s chapters.s sparring.s battle_entry.s arrival.s ginyu.s save.s rev1.cfg
  BYPRODUCTS startup.o launch.o driver.o VERBATIM)
add_custom_target(cartridge-sections ALL DEPENDS sections.bin)

# Validate in a fresh file before replacing the last verified build.
set(image "${CMAKE_CURRENT_BINARY_DIR}/rev1.sfc")
if(DBZ_TEST_ROM)
  file(REAL_PATH "${DBZ_TEST_ROM}" original)
else()
  set(original "-")
endif()
if(EXISTS "${image}")
  file(REAL_PATH "${image}" destination)
else()
  set(destination "${image}")
endif()
if(original STREQUAL destination)
  message(FATAL_ERROR "Keep the original image outside the cartridge output path")
endif()
add_custom_target(cartridge
  COMMAND dbz-rebuild "${original}" sections.bin "${image}.new"
  COMMAND "${CMAKE_COMMAND}" -E rename "${image}.new" "${image}"
  DEPENDS dbz-rebuild cartridge-sections VERBATIM)
add_test(NAME cartridge_rebuild COMMAND "${CMAKE_COMMAND}"
  "-DBUILDER=$<TARGET_FILE:dbz-rebuild>" "-DROM=${original}"
  "-DCA65=${CA65}" "-DLD65=${LD65}"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/test.cmake")

add_executable(test-compress test_compress.c compress.c)
target_link_libraries(test-compress PRIVATE dbz_engine)
add_test(NAME graphics_compression COMMAND test-compress)
