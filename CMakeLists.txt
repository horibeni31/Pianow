cmake_minimum_required(VERSION 3.10)
project(Pianow LANGUAGES CXX)
# For the names of the packages. Releases set it from their git tag.
set(PIANOW_VERSION "0.0.0" CACHE STRING "Version of the packages")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8)
endif()

# RtMidi becomes a part of the program, so it's not installed and doesn't need
# to be found at run time.
set(RTMIDI_BUILD_SHARED_LIBS OFF)
set(RTMIDI_BUILD_TESTING OFF CACHE BOOL "Build test programs" FORCE)
add_subdirectory(rtmidi EXCLUDE_FROM_ALL)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 COMPONENTS Widgets REQUIRED)

# Everything but main(), shared with the tests.
add_library(PianowLib STATIC
  src/chord.cpp
  src/chord.h
  src/deviceselection.cpp
  src/deviceselection.h
  src/exercise.cpp
  src/exercise.h
  src/fallingnoteswidget.cpp
  src/fallingnoteswidget.h
  src/key.cpp
  src/key.h
  src/keyboardlayout.h
  src/keyboardwidget.cpp
  src/keyboardwidget.h
  src/mainwindow.cpp
  src/mainwindow.h
  src/mainwindow.ui
  src/midicontroller.cpp
  src/midicontroller.h
  src/midimessage.cpp
  src/midimessage.h
  src/notation.cpp
  src/notation.h
  src/note.cpp
  src/note.h
  src/practicedialog.cpp
  src/practicedialog.h
  src/practicedialog.ui
  src/practicestats.cpp
  src/practicestats.h
  src/progressdialog.cpp
  src/progressdialog.h
  src/progressdialog.ui
  src/score.cpp
  src/score.h
  src/settings.cpp
  src/settings.h
  src/settingsdialog.cpp
  src/settingsdialog.h
  src/settingsdialog.ui
  src/sheetwidget.cpp
  src/sheetwidget.h
  src/song.cpp
  src/song.h
  src/songdialog.cpp
  src/songdialog.h
  src/songdialog.ui
  src/songplayer.cpp
  src/songplayer.h
  src/staffwidget.cpp
  src/staffwidget.h
  src/staffwidget.ui
  src/theme.cpp
  src/theme.h
)
target_include_directories(PianowLib PUBLIC src)
target_link_libraries(PianowLib PUBLIC Qt5::Widgets rtmidi)

# Resources in a static library wouldn't be loaded, so each program has them.
add_executable(Pianow WIN32 src/main.cpp resources.qrc)
if(WIN32)
  target_sources(Pianow PRIVATE packaging/pianow.rc)
endif()
target_link_libraries(Pianow PianowLib)

if(WIN32)
  # Everything in one folder, windeployqt adds Qt to it.
  install(TARGETS Pianow DESTINATION .)
  install(FILES LICENSE DESTINATION . RENAME LICENSE.txt)
  set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
  include(InstallRequiredSystemLibraries)
else()
  include(GNUInstallDirs)
  install(TARGETS Pianow DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(FILES packaging/pianow.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES resources/icon.png
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
    RENAME pianow.png)
  install(FILES LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/pianow RENAME copyright)
endif()

set(CPACK_PACKAGE_NAME pianow)
string(REPLACE "-" "~" CPACK_PACKAGE_VERSION "${PIANOW_VERSION}")
set(CPACK_PACKAGE_CONTACT
  "Benedek Horvath <horibeni31@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
  "Learn to read sheet music with your MIDI piano")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/horibeni31/Pianow")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION sound)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_STRIP_FILES ON)
include(CPack)

option(PIANOW_BUILD_TESTS "Build the tests" ON)
if(PIANOW_BUILD_TESTS)
  enable_testing()
  find_package(Qt5 COMPONENTS Test REQUIRED)
  add_executable(PianowTests tests/tests.cpp resources.qrc)
  target_link_libraries(PianowTests PianowLib Qt5::Test)
  add_test(NAME PianowTests COMMAND PianowTests)
  set_tests_properties(PianowTests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
