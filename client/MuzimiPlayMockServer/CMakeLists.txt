cmake_minimum_required(VERSION 3.19)
project(MuzimiPlayMockServer LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt6 REQUIRED COMPONENTS HttpServer) #添加网络模块

qt_standard_project_setup()

qt_add_executable(MuzimiPlayMockServer
    WIN32 MACOSX_BUNDLE
    main.cpp
    muzimiplayserver.cpp
    muzimiplayserver.h
    muzimiplayserver.ui
    httpserver.h httpserver.cpp
    util.h
)

target_link_libraries(MuzimiPlayMockServer
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt6::HttpServer
)

install(TARGETS MuzimiPlayMockServer
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET MuzimiPlayMockServer
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
