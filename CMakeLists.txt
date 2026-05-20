cmake_minimum_required(VERSION 3.16)
project(SnapWrapDZ VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# ---- Qt6 (fallback Qt5) ----
find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
    set(QT_LIBS Qt6::Widgets)
    message(STATUS "Using Qt6")
else()
    find_package(Qt5 5.15 COMPONENTS Widgets REQUIRED)
    set(QT_LIBS Qt5::Widgets)
    message(STATUS "Using Qt5")
endif()

# ---- Fetch build tools ----
include(FetchContent)
FetchContent_Declare(appimagetool
    URL https://github.com/AppImage/AppImageKit/releases/download/continuous/appimagetool-x86_64.AppImage
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/tools
    DOWNLOAD_NO_EXTRACT YES
    DOWNLOAD_NAME appimagetool
)
FetchContent_Declare(linuxdeploy
    URL https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/tools
    DOWNLOAD_NO_EXTRACT YES
    DOWNLOAD_NAME linuxdeploy
)
if(NOT EXISTS ${CMAKE_SOURCE_DIR}/tools/appimagetool)
    FetchContent_MakeAvailable(appimagetool)
    file(CHMOD ${CMAKE_SOURCE_DIR}/tools/appimagetool PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endif()
if(NOT EXISTS ${CMAKE_SOURCE_DIR}/tools/linuxdeploy)
    FetchContent_MakeAvailable(linuxdeploy)
    file(CHMOD ${CMAKE_SOURCE_DIR}/tools/linuxdeploy PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endif()

set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/builder.cpp
    src/settings.cpp
    src/translations.cpp
)

set(HEADERS
    src/mainwindow.h
    src/builder.h
    src/settings.h
    src/translations.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})
target_link_libraries(${PROJECT_NAME} PRIVATE ${QT_LIBS})
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---- Tests ----
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Test)
    add_executable(snapwrapdz_tests tests/test_builder.cpp src/builder.cpp)
    target_link_libraries(snapwrapdz_tests PRIVATE ${QT_LIBS} Qt6::Test)
    target_include_directories(snapwrapdz_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    add_test(NAME SnapWrapDZTests COMMAND snapwrapdz_tests)
endif()

# ---- Install ----
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
install(DIRECTORY icons/ DESTINATION share/SnapWrapDZ/icons)
install(FILES icons/SnapWrapDZ_48.png DESTINATION share/icons/hicolor/48x48/apps RENAME snapwrapdz.png)
install(FILES icons/SnapWrapDZ_256.png DESTINATION share/icons/hicolor/256x256/apps RENAME snapwrapdz.png)
install(FILES icons/SnapWrapDZ.png DESTINATION share/icons/hicolor/512x512/apps)
install(DIRECTORY tools/ DESTINATION share/SnapWrapDZ/tools)
