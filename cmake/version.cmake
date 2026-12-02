# Skriver version.r ('vers' för Visa info) och tornet_version.h (versionen som text för loggen och titeln).
# Körs vid varje bygge (målet tornet_version i CMakeLists.txt), så att ett utvecklingsbygge alltid visar den
# commit det byggdes ur; filerna skrivs bara om när innehållet ändras.
#
# In: KALLA, UT, VERS_MAJOR, VERS_MINOR, VERS_PATCH, VERS_BOKSTAV, TORNET_VERSION (0.9, 0.9a …),
#     TORNET_UTGAVA (ON för en utgåva från tools/slapp.sh).
if(TORNET_UTGAVA)
    set(TORNET_VISAS "${TORNET_VERSION}")
    set(TORNET_UTV 0)
else()
    # utvecklingsbygge: "0.9 utv 7a0fec0", och ett + när arbetskatalogen har ändringar som inte är committade
    execute_process(COMMAND git rev-parse --short HEAD WORKING_DIRECTORY "${KALLA}"
        OUTPUT_VARIABLE HASH OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE GITFEL)
    if(GITFEL OR NOT HASH)
        set(HASH "okänd")
    endif()
    execute_process(COMMAND git diff --quiet HEAD -- src CMakeLists.txt WORKING_DIRECTORY "${KALLA}"
        RESULT_VARIABLE ANDRAD ERROR_QUIET)
    if(ANDRAD)
        set(HASH "${HASH}+")
    endif()
    set(TORNET_VISAS "${TORNET_VERSION} utv ${HASH}")
    set(TORNET_UTV 1)
endif()
configure_file("${KALLA}/src/mac/version.r.in" "${UT}/version.r" @ONLY)
configure_file("${KALLA}/src/mac/tornet_version.h.in" "${UT}/tornet_version.h" @ONLY)
