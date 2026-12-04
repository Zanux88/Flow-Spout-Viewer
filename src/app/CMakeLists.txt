# © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
# Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
# È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
# Rilasciato sotto Licenza Commerciale Proprietaria.

# The window and the program.

add_library(fsv_app_lib STATIC
    theme.cpp theme.h
    widgets.cpp widgets.h
    receiver_hub.cpp receiver_hub.h
    frame_view.cpp frame_view.h
    output_window.cpp output_window.h
    gpu_view.h
    main_window.cpp main_window.h
    ${PROJECT_SOURCE_DIR}/resources/flow_spout_viewer.qrc)
target_include_directories(fsv_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fsv_app_lib PUBLIC fsv_core Qt6::Widgets Qt6::OpenGLWidgets)
target_compile_definitions(fsv_app_lib PUBLIC FSV_VERSION="${PROJECT_VERSION}")
target_compile_options(fsv_app_lib PRIVATE ${FSV_WARNINGS})
# The outputs on the graphics card: DirectX 11 through spoutDX on Windows,
# the CPU elsewhere. The DirectX file is built without our warnings, like the
# Spout SDK it includes (Qt needs /permissive-, which C++20 sets anyway).
if(WIN32)
    target_sources(fsv_app_lib PRIVATE gpu_view_win.cpp)
    if(MSVC)
        set_source_files_properties(gpu_view_win.cpp PROPERTIES COMPILE_OPTIONS "/W1")
    endif()
    target_link_libraries(fsv_app_lib PRIVATE fsv_spout d3d11 dxgi d3dcompiler)
else()
    target_sources(fsv_app_lib PRIVATE gpu_view_none.cpp)
endif()

set(extra)
if(WIN32)
    set(FSV_TITLE "Flow Spout Viewer")
    set(FSV_EXE "flow-spout-viewer")
    set(FSV_ICON "${PROJECT_SOURCE_DIR}/resources/flow-spout-viewer.ico")
    configure_file(${PROJECT_SOURCE_DIR}/resources/flow-spout-viewer.rc.in ${CMAKE_CURRENT_BINARY_DIR}/flow-spout-viewer.rc @ONLY)
    set(extra ${CMAKE_CURRENT_BINARY_DIR}/flow-spout-viewer.rc)
endif()
add_executable(flow-spout-viewer WIN32 main.cpp ${extra})
target_link_libraries(flow-spout-viewer PRIVATE fsv_app_lib)
target_compile_options(flow-spout-viewer PRIVATE ${FSV_WARNINGS})
install(TARGETS flow-spout-viewer RUNTIME DESTINATION .)
