add_executable(faxprogramm
    ExitCodes.h
    Terminal.cpp
    Terminal.h
    main.cpp
)

target_link_libraries(faxprogramm PRIVATE faxprogramm_core Qt6::Gui)
target_compile_definitions(faxprogramm PRIVATE QT_NO_CAST_FROM_ASCII)
faxprogramm_set_warnings(faxprogramm)

install(TARGETS faxprogramm RUNTIME DESTINATION bin)
