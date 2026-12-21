cmake_minimum_required(VERSION 3.16)
project(drunken_goddess_switch C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CORE_SRCS
    src/core/types.c
    src/core/rng.c
    src/core/crc32.c
    src/core/utf8.c
    src/diagnostics/diag.c
    src/input/input.c
    src/resources/resources.c
    src/save/save.c
    src/audio/audio.c
    src/gameplay/game_state.c
    src/app/app.c
)

add_executable(test_runner ${CORE_SRCS} tests/test_runner.c)
target_link_libraries(test_runner PRIVATE m)
target_compile_options(test_runner PRIVATE -Wall -Wextra -Werror)
target_compile_definitions(test_runner PRIVATE _POSIX_C_SOURCE=200809L)

enable_testing()
add_test(NAME core_unit_and_stress COMMAND test_runner)
