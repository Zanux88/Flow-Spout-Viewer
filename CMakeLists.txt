# © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
# Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
# È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
# Rilasciato sotto Licenza Commerciale Proprietaria.

cmake_minimum_required(VERSION 3.21)

project(FlowSpoutViewer
    VERSION 0.2.0
    DESCRIPTION "Flow Spout Viewer - Spout senders and virtual screens for Flow"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(FSV_BUILD_TESTS "Build the tests" ON)
option(FSV_BUILD_APP "Build the program (Qt Widgets)" ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets OpenGLWidgets)
if(FSV_BUILD_TESTS)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
endif()

# Our own warnings, not on the Spout SDK.
if(MSVC)
    set(FSV_WARNINGS /W4 /permissive- /utf-8 /Zc:__cplusplus /EHsc)
    add_compile_options($<$<CONFIG:Release>:/Zi>)
    add_link_options($<$<CONFIG:Release>:/DEBUG> $<$<CONFIG:Release>:/OPT:REF> $<$<CONFIG:Release>:/OPT:ICF>)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    set(FSV_WARNINGS -Wall -Wextra -Wno-missing-field-initializers)
endif()

# The Spout 2 SDK (BSD licence, third_party/spout2): SpoutDX and the parts of
# SpoutGL it needs, compiled in, with our backend on it
# (src/core/backend_spout.cpp). Built with the SDK's own settings, not our
# warnings and /permissive-. Windows only.
if(WIN32)
    add_library(fsv_spout STATIC
        src/core/backend_spout.cpp
        third_party/spout2/SpoutDX.cpp
        third_party/spout2/SpoutCopy.cpp
        third_party/spout2/SpoutDirectX.cpp
        third_party/spout2/SpoutFrameCount.cpp
        third_party/spout2/SpoutSenderNames.cpp
        third_party/spout2/SpoutSharedMemory.cpp
        third_party/spout2/SpoutUtils.cpp)
    target_include_directories(fsv_spout SYSTEM PUBLIC third_party/spout2)
    target_include_directories(fsv_spout PRIVATE src/core)
    target_compile_definitions(fsv_spout PUBLIC SPOUT_BUILD_STATIC)
    if(MSVC)
        target_compile_options(fsv_spout PRIVATE /W0 /EHsc /utf-8 /Zc:__cplusplus)
    endif()
    target_link_libraries(fsv_spout PUBLIC Qt6::Core Qt6::Gui d3d11 dxgi d3d9 winmm version comctl32 shlwapi psapi user32 gdi32 shell32 ole32 advapi32)
endif()

# The senders, the virtual screens, the numbers: no widgets.
set(fsv_core_sources
    src/core/sender.cpp src/core/sender.h
    src/core/backend_demo.cpp
    src/core/virtual_screens.cpp src/core/virtual_screens.h
    src/core/frame_stats.cpp src/core/frame_stats.h)
add_library(fsv_core STATIC ${fsv_core_sources})
target_include_directories(fsv_core PUBLIC src/core)
target_link_libraries(fsv_core PUBLIC Qt6::Core Qt6::Gui)
target_compile_options(fsv_core PRIVATE ${FSV_WARNINGS})
if(WIN32)
    target_link_libraries(fsv_core PRIVATE fsv_spout)
endif()

if(FSV_BUILD_APP)
    add_subdirectory(src/app)
endif()

if(FSV_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
