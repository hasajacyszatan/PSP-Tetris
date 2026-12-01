cmake_minimum_required(VERSION 3.11)

project(PSPTetris)

# ── Ustawienia debugowania (PSPdev + debugger PPSSPP) ───────────────────────────
# PPSSPP czyta nazwy funkcji i numery linii z niestripowanego ELF leżącego
# obok EBOOT.PBP. W trybie Debug create_pbp_file NIE wywołuje psp-strip,
# więc kopiujemy ten ELF z rozszerzeniem .elf.
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type (Debug zalecany do PPSSPP)" FORCE)
endif()
# PPSSPP i psp-addr2line rozumieją DWARF 2-4 (GCC 15 domyślnie daje wersję 5).
set(CMAKE_C_FLAGS_DEBUG   "${CMAKE_C_FLAGS_DEBUG} -g3 -gdwarf-4 -O0 -fno-omit-frame-pointer")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g3 -gdwarf-4 -O0 -fno-omit-frame-pointer")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SOURCES
    src/main.cpp
    src/tetromino_data.cpp
    src/tetris_table.cpp
    src/falling_block.cpp
    src/background.cpp
    src/info_board.cpp
    src/game.cpp
    src/multiplayer.cpp
    src/multiplayer_waiting_room.cpp
    src/game_menu.cpp
    src/level_selector.cpp
    src/game_over_screen.cpp
    src/network.cpp
)

add_executable(${PROJECT_NAME} ${SOURCES})

include(FindPkgConfig)
pkg_search_module(SDL2 REQUIRED sdl2)
pkg_search_module(SDL2_MIXER REQUIRED SDL2_mixer)
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_MIXER_INCLUDE_DIRS}
)
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${SDL2_LIBRARIES}
    ${SDL2_MIXER_LIBRARIES}
    # pspkernel
    pspctrl
    SDL2_net          # SDLNet_Init / SDLNet_ResolveHost w main.cpp
    SDL2_ttf
    freetype
    png
    z
    m
    SDL2_image
    SDL2_net
    bz2
    harfbuzz
    jpeg
    pspdebug
    pspgum 
    intrafont
)

if(PSP)
    create_pbp_file(
        TARGET ${PROJECT_NAME}
        ICON_PATH NULL
        BACKGROUND_PATH NULL
        PREVIEW_PATH NULL
        TITLE ${PROJECT_NAME}
        VERSION 01.00
    )

    # Symboly dla PPSSPP: EBOOT.PBP + PSPTetris.elf w tym samym folderze.
    add_custom_command(
        TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:${PROJECT_NAME}>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/$<TARGET_FILE_NAME:${PROJECT_NAME}>.elf
        COMMENT "Kopiowanie niestripowanego ELF dla debuggera PPSSPP"
    )
endif()
