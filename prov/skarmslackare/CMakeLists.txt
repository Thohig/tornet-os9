# Prov för docs/egen-skarmslackare.md: små program som svarar på frågor om Mac OS 9, inte delar av Tornet.
#
#   mkdir build && cd build
#   cmake .. -DCMAKE_TOOLCHAIN_FILE=$HOME/git/Retro68-build/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake
#   cmake --build .
#
# Skarmprov (APPL): Power Manager, gammatabeller, DrawSprocket-tonning, mappar och processer, till en logg.
# ProvCdev.bin (MacBinary, typ cdev): en kontrollpanel vars 'cdev' är PowerPC-kod som accelererad resurs.
cmake_minimum_required(VERSION 3.10)
project(SkarmslackarProv C)

add_application(Skarmprov skarmprov.c skarmprov.r CREATOR "TvSp")
set_target_properties(Skarmprov PROPERTIES COMPILE_OPTIONS "-std=gnu89;-Wall;-Wno-pointer-sign;-Wdeclaration-after-statement")
target_link_libraries(Skarmprov PowerMgrLib DrawSprocketLib)

# Kontrollpanelen byggs som Samples/WDEF i Retro68: ett vanligt ELF-program med ingången ProvCdev, som MakePEF
# gör till ett PEF-fragment och Rez lägger bakom en RoutineDescriptor ('rdes').
add_executable(ProvCdev provcdev.c)
set_target_properties(ProvCdev PROPERTIES
    COMPILE_OPTIONS "-std=gnu89;-Wall;-Wno-pointer-sign;-ffunction-sections"
    LINK_FLAGS "-Wl,-eProvCdev -Wl,-gc-sections")
add_custom_command(OUTPUT ProvCdev.pef COMMAND ${MAKE_PEF} ProvCdev -o ProvCdev.pef DEPENDS ProvCdev)
if (REZ_INCLUDE_PATH)
    set(REZ_INCLUDE_FLAG -I${REZ_INCLUDE_PATH})
endif()
add_custom_command(
    OUTPUT ProvCdev.bin
    COMMAND ${REZ} ${REZ_INCLUDE_FLAG} ${CMAKE_CURRENT_SOURCE_DIR}/provcdev.r -o ProvCdev.bin -t cdev -c TvCp
    DEPENDS ProvCdev.pef provcdev.r)
add_custom_target(ProvCdev_cdev ALL DEPENDS ProvCdev.bin)
