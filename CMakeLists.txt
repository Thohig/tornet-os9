# Tornet för Mac OS 9.2.2 (Retro68, PowerPC, klassiska Toolboxet).
#
#   mkdir build && cd build
#   cmake .. -DCMAKE_TOOLCHAIN_FILE=$HOME/git/Retro68-build/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake
#   cmake --build .
#
# Eller: mac9 --utm i den här mappen (bygger, installerar, kör och tar en skärmbild).
#
# Provbygge som börjar i ett bestämt dygn, framspolat till ett klockslag (en incident):
#   cmake .. -DPROV_FRO=1 -DPROV_TIMME=15.5      (tillbaka: cmake .. -UPROV_FRO -UPROV_TIMME)
cmake_minimum_required(VERSION 3.10)
# Versionen finns bara här: den hamnar i 'vers'-resursen och i filnamnen från tools/paketera.sh.
project(Tornet VERSION 0.9 LANGUAGES C)
# Utgåvorna mellan två versioner får en bokstav: 0.9a, 0.9b … (cmake .. -DTORNET_BOKSTAV=a). tools/slapp.sh
# väljer nästa bokstav själv ur taggarna och bygger med -DTORNET_UTGAVA=ON. Annars är bygget ett utvecklingsbygge,
# som visar "0.9 utv <commit>" i Visa info, i loggen och i fönstrets titel (cmake/version.cmake).
set(TORNET_BOKSTAV "" CACHE STRING "bokstaven efter versionen, till exempel a i 0.9a")
if(NOT TORNET_BOKSTAV MATCHES "^[a-z]?$")
    message(FATAL_ERROR "TORNET_BOKSTAV ska vara en bokstav a–z eller tom, inte ${TORNET_BOKSTAV}")
endif()
set(TORNET_VERSION ${PROJECT_VERSION}${TORNET_BOKSTAV})
option(TORNET_UTGAVA "bygget är en utgåva (tools/slapp.sh), inte ett utvecklingsbygge" OFF)

include_directories(src)

# 'vers' (1): versionen i BCD, en siffra per halvbyte (0.9 blir 0x00, 0x90)
set(VERS_MAJOR ${PROJECT_VERSION_MAJOR})
if(PROJECT_VERSION_MAJOR LESS 10)
    set(VERS_MAJOR 0${PROJECT_VERSION_MAJOR})
endif()
set(VERS_MINOR ${PROJECT_VERSION_MINOR})
set(VERS_PATCH 0)
if(PROJECT_VERSION_PATCH)
    set(VERS_PATCH ${PROJECT_VERSION_PATCH})
endif()
# Bokstaven blir 'vers':s nonRelRev (a = 1, b = 2 …), så att Findern kan jämföra två utgåvor.
set(VERS_BOKSTAV 0)
if(TORNET_BOKSTAV)
    string(FIND "abcdefghijklmnopqrstuvwxyz" ${TORNET_BOKSTAV} VERS_BOKSTAV)
    math(EXPR VERS_BOKSTAV "${VERS_BOKSTAV} + 1")
endif()
# version.r och tornet_version.h: nu, och om vid varje bygge (ett utvecklingsbygge visar sin commit)
set(VERSION_ARGS -DKALLA=${CMAKE_SOURCE_DIR} -DUT=${CMAKE_BINARY_DIR} -DVERS_MAJOR=${VERS_MAJOR} -DVERS_MINOR=${VERS_MINOR}
    -DVERS_PATCH=${VERS_PATCH} -DVERS_BOKSTAV=${VERS_BOKSTAV} -DTORNET_VERSION=${TORNET_VERSION} -DTORNET_UTGAVA=${TORNET_UTGAVA})
execute_process(COMMAND ${CMAKE_COMMAND} ${VERSION_ARGS} -P ${CMAKE_SOURCE_DIR}/cmake/version.cmake)
add_custom_target(tornet_version ALL COMMAND ${CMAKE_COMMAND} ${VERSION_ARGS} -P ${CMAKE_SOURCE_DIR}/cmake/version.cmake
    BYPRODUCTS ${CMAKE_BINARY_DIR}/version.r ${CMAKE_BINARY_DIR}/tornet_version.h)
include_directories(${CMAKE_BINARY_DIR})

file(GLOB KARNA src/karna/*.c)
add_application(Tornet
    src/mac/main.c
    src/mac/kopiera.c
    src/mac/panel.c
    src/kort.c
    src/beskriv.c
    src/rita.c
    src/rita_liv.c
    src/rita_hall.c
    src/rita_tak.c
    src/rita_inc.c
    src/rita_text.c
    src/regi.c
    src/ljud.c
    src/mac/ljud_mac.c
    src/mac/tal_mac.c
    src/mac/start_mac.c
    ${KARNA}
    src/mac/tornet.r
    src/mac/ikon.r
    ${CMAKE_BINARY_DIR}/version.r
    CREATOR "TrnT"
)
add_dependencies(Tornet tornet_version)   # (versionen skrivs om före bygget)
# Finder läser programmets BNDL (ikonen) bara om flaggan hasBundle är satt.
add_custom_command(TARGET Tornet_APPL POST_BUILD
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/bundleflagga.py Tornet.bin
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_target_properties(Tornet PROPERTIES COMPILE_OPTIONS "-std=gnu89;-O2;-ffp-contract=off;-Wdeclaration-after-statement;-ffunction-sections;-Wall;-Wno-pointer-sign")
set_target_properties(Tornet PROPERTIES LINK_FLAGS "-Wl,-gc-sections")
target_link_libraries(Tornet m SpeechLib)

# Tornet vila: skärmsläckaren (docs/skarmslackare.md). Samma kärna, ritning och regissör, ett tunnare skal.
add_application(TornetVila
    src/mac/skarmslackare/vila.c
    src/mac/kopiera.c
    src/rita.c
    src/rita_liv.c
    src/rita_hall.c
    src/rita_tak.c
    src/rita_inc.c
    src/rita_text.c
    src/regi.c
    src/beskriv.c
    ${KARNA}
    src/mac/skarmslackare/vila.r
    src/mac/ikon.r
    CREATOR "TrnV"
)
# (Finder läser ikonen bara om hasBundle är satt, som för Tornet)
add_custom_command(TARGET TornetVila_APPL POST_BUILD
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/bundleflagga.py TornetVila.bin
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_target_properties(TornetVila PROPERTIES COMPILE_OPTIONS "-std=gnu89;-O2;-ffp-contract=off;-Wdeclaration-after-statement;-ffunction-sections;-Wall;-Wno-pointer-sign")
set_target_properties(TornetVila PROPERTIES LINK_FLAGS "-Wl,-gc-sections")
target_link_libraries(TornetVila m MenusLib)

# Tornet vakt: bakgrundsprogrammet som startar Tornet vila när ingen rört datorn.
add_application(TornetVakt
    src/mac/skarmslackare/vakt.c
    src/mac/skarmslackare/vaktprefs.c
    src/mac/skarmslackare/vakt.r
    TYPE "appe"
    CREATOR "TrnW"
)
set_target_properties(TornetVakt PROPERTIES COMPILE_OPTIONS "-std=gnu89;-O2;-Wdeclaration-after-statement;-Wall;-Wno-pointer-sign")
target_link_libraries(TornetVakt PowerMgrLib MenusLib DrawSprocketLib)

# Inställningspanelen för skärmsläckaren: ett program av typen APPC i Kontrollpaneler.
add_application(TornetVaktPanel
    src/mac/skarmslackare/vaktpanel.c
    src/mac/skarmslackare/vaktprefs.c
    src/mac/skarmslackare/vaktpanel.r
    TYPE "APPC"
    CREATOR "TrnP"
)
set_target_properties(TornetVaktPanel PROPERTIES COMPILE_OPTIONS "-std=gnu89;-O2;-Wdeclaration-after-statement;-Wall;-Wno-pointer-sign")
target_link_libraries(TornetVaktPanel AppearanceLib ControlsLib DialogsLib)

if(DEFINED PROV_FRO AND DEFINED PROV_TIMME)
    target_compile_definitions(Tornet PRIVATE PROV_FRO=${PROV_FRO} PROV_TIMME=${PROV_TIMME})
endif()
