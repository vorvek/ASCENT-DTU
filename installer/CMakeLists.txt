# ASCENT: the installer tools and the install rules (docs/install.md).
#
#   cmake --preset release
#   cmake --build --preset release
#   cmake --install build-rel --prefix <staging>
#
# The staging folder gets ascent.exe, the tools, the runtime DLLs and the
# files that the setup script (ascent.iss) needs.

# The list of the 1.3 patch files, as a C table for ascent-import.
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/patch13.txt PATCH13_LINES REGEX "^[0-9a-f]")
set(PATCH13_C "")
set(PATCH13_N 0)
foreach(line ${PATCH13_LINES})
  string(REGEX MATCH "^([0-9a-f]+) ([0-9]+) ([^ ]+)" _ ${line})
  string(APPEND PATCH13_C "\t{ \"${CMAKE_MATCH_3}\", ${CMAKE_MATCH_2}, \"${CMAKE_MATCH_1}\" },\n")
  math(EXPR PATCH13_N "${PATCH13_N} + 1")
endforeach()
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/patch13_list.h.tmp
  "// Generated from installer/patch13.txt. Do not edit.\n"
  "typedef struct { const char *name; long long size; const char *sha256; } patch13_file;\n"
  "#define N_PATCH13 ${PATCH13_N}\n"
  "static const patch13_file Patch13[N_PATCH13] = {\n${PATCH13_C}};\n")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/patch13_list.h.tmp ${CMAKE_CURRENT_BINARY_DIR}/patch13_list.h COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/patch13.txt)

# update.c: the program update (versions, the releases of GitHub, the check
# of the download). It has no network code: the programs give it.
add_library(ascent_inst STATIC src/inst.c src/update.c)
target_include_directories(ascent_inst PUBLIC src)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(ascent_inst PRIVATE -Wall -Wno-unused-function)
endif()

# ASCENT: ascent-import also builds on the other systems (inst.c has the
# file functions of each). The rest of this file is for Windows only.
add_executable(ascent-import src/ascent_import.c)
target_include_directories(ascent-import PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(ascent-import PRIVATE ascent_inst)

# The test of the ZIP reader (test/make_test_zip.py makes its archive).
set(TEST_INST_DIR ${CMAKE_CURRENT_BINARY_DIR}/test_inst_tmp)
file(MAKE_DIRECTORY ${TEST_INST_DIR})
add_executable(test_inst test/test_inst.c)
target_include_directories(test_inst PRIVATE test)
target_link_libraries(test_inst PRIVATE ascent_inst)
add_test(NAME test_inst COMMAND test_inst ${TEST_INST_DIR})

# The test of the program update: the versions, the JSON of the releases,
# and the download, check and start with local files (no network).
set(TEST_UPDATE_DIR ${CMAKE_CURRENT_BINARY_DIR}/test_update_tmp)
file(MAKE_DIRECTORY ${TEST_UPDATE_DIR})
add_executable(test_update test/test_update.c)
target_link_libraries(test_update PRIVATE ascent_inst)
add_test(NAME test_update COMMAND test_update ${TEST_UPDATE_DIR})

# The launcher (docs/install.md, "The launcher"): the settings of the one
# table of the settings (engine/main/dtuopts_table.h), the text of the
# program in the other languages (engine/lang/<code>_port.catalog, as for the
# game) and the check for a new release. Windows: a window; Linux: a message box of SDL3.
set(LAUNCHER_LANG_C)
foreach(code es de fr it)
  set(LANG_C ${CMAKE_CURRENT_BINARY_DIR}/launcher_lang_${code}.c)
  add_custom_command(OUTPUT ${LANG_C}
    COMMAND ${CMAKE_COMMAND} -DIN=${CMAKE_SOURCE_DIR}/engine/lang/${code}_port.catalog -DOUT=${LANG_C}
      -DNAME=Lang_port_${code} -P ${CMAKE_SOURCE_DIR}/cmake/embed_text.cmake
    DEPENDS ${CMAKE_SOURCE_DIR}/engine/lang/${code}_port.catalog ${CMAKE_SOURCE_DIR}/cmake/embed_text.cmake
    VERBATIM)
  list(APPEND LAUNCHER_LANG_C ${LANG_C})
endforeach()
add_library(launcher_core STATIC src/launcher_core.c ${LAUNCHER_LANG_C})
target_include_directories(launcher_core PUBLIC src ${CMAKE_SOURCE_DIR}/engine/main)
target_link_libraries(launcher_core PUBLIC ascent_inst)
if(WIN32)
  add_executable(ascent-launcher WIN32 src/ascent_launcher.c res/tools.rc)
  target_link_libraries(ascent-launcher PRIVATE launcher_core comctl32 shell32)
  target_link_options(ascent-launcher PRIVATE -static -static-libgcc)
else()
  add_executable(ascent-launcher src/ascent_launcher.c)
  target_link_libraries(ascent-launcher PRIVATE launcher_core SDL3::SDL3)
endif()
target_compile_definitions(ascent-launcher PRIVATE ASCENT_PROGRAM_VERSION="${ASCENT_VERSION}")

# The test of the launcher: ascent.cfg from the table, the catalog
set(TEST_LAUNCHER_DIR ${CMAKE_CURRENT_BINARY_DIR}/test_launcher_tmp)
file(MAKE_DIRECTORY ${TEST_LAUNCHER_DIR})
add_executable(test_launcher test/test_launcher.c)
target_link_libraries(test_launcher PRIVATE launcher_core)
# the sources: the test checks that each text of the windows has a translation in each language
target_compile_definitions(test_launcher PRIVATE ASCENT_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME test_launcher COMMAND test_launcher ${TEST_LAUNCHER_DIR})

if(NOT WIN32)
  return()
endif()

# The tools link the MinGW runtime statically: they need no DLL.
set(TOOL_LINK_OPTIONS -static -static-libgcc)
target_sources(ascent-import PRIVATE res/tools.rc)
target_link_options(ascent-import PRIVATE ${TOOL_LINK_OPTIONS})

add_executable(ascent-content WIN32 src/ascent_content.c res/tools.rc)
target_link_libraries(ascent-content PRIVATE launcher_core winhttp comctl32 shell32)
target_link_options(ascent-content PRIVATE ${TOOL_LINK_OPTIONS})
# The installed version for the program update (ASCENT_VERSION of
# engine/main/CMakeLists.txt, given by installer/build.sh; empty: "dev")
target_compile_definitions(ascent-content PRIVATE ASCENT_PROGRAM_VERSION="${ASCENT_VERSION}")

# The game: the icon and the manifest; in the release build no console.
target_sources(ascent PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/res/ascent.rc)
if(ASCENT_RELEASE)
  target_link_options(ascent PRIVATE -mwindows -static-libgcc)
endif()

# The install rules. ascent is not in the default build: build it first
# (the build preset "release" does).
get_filename_component(ASCENT_CC_DIR ${CMAKE_C_COMPILER} DIRECTORY)
install(TARGETS ascent ascent-import ascent-content ascent-launcher
  RUNTIME_DEPENDENCIES
    PRE_EXCLUDE_REGEXES "^api-ms-" "^ext-ms-"
    POST_EXCLUDE_REGEXES ".*[Ss]ystem32/.*" ".*[Ww][Ii][Nn][Dd][Oo][Ww][Ss]/.*"
    DIRECTORIES ${ASCENT_CC_DIR}
  RUNTIME DESTINATION .
)
install(FILES content.ini DESTINATION .)
install(FILES ${CMAKE_SOURCE_DIR}/engine/readme.txt DESTINATION . RENAME LICENSE-PARALLAX.txt)
# SDL3.dll of MSYS2 (zlib license): its license text goes with it.
if(EXISTS ${ASCENT_CC_DIR}/../share/licenses/SDL3/LICENSE.txt)
  install(FILES ${ASCENT_CC_DIR}/../share/licenses/SDL3/LICENSE.txt DESTINATION . RENAME LICENSE-SDL3.txt)
endif()
