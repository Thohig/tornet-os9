# Karnprov: kör ett lugnt dygn i C-kärnan på Mac OS 9 och mäter farten (steg 2h).
#   cd test/karnprov && mac9 --utm --seconds 60
cmake_minimum_required(VERSION 3.10)
project(Karnprov C)

set(TORNET ${CMAKE_CURRENT_SOURCE_DIR}/../..)
include_directories(${TORNET}/src ${TORNET}/src/karna)
file(GLOB KARNA ${TORNET}/src/karna/*.c)

add_application(Karnprov
    karnprov.c
    karnprov.r
    ${KARNA}
    CREATOR "TrnK"
)
set_target_properties(Karnprov PROPERTIES COMPILE_OPTIONS "-std=gnu89;-O2;-ffp-contract=off;-ffunction-sections;-Wall;-Wno-pointer-sign")
set_target_properties(Karnprov PROPERTIES LINK_FLAGS "-Wl,-gc-sections")
target_link_libraries(Karnprov m)
