# © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
# Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
# È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
# Rilasciato sotto Licenza Commerciale Proprietaria.

add_executable(core_tests core_tests.cpp)
target_link_libraries(core_tests PRIVATE fsv_core Qt6::Test)
add_test(NAME core_tests COMMAND core_tests)
set_tests_properties(core_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

if(FSV_BUILD_APP)
    add_executable(app_tests app_tests.cpp)
    target_link_libraries(app_tests PRIVATE fsv_app_lib Qt6::Test)
    add_test(NAME app_tests COMMAND app_tests)
    set_tests_properties(app_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
