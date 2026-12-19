cmake_minimum_required(VERSION 3.19)
project(COM2TCP LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network SerialPort)

qt_standard_project_setup()

qt_add_executable(COM2TCP
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

target_link_libraries(COM2TCP
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt6::Network
        Qt6::SerialPort
)

install(TARGETS COM2TCP
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET COM2TCP
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
