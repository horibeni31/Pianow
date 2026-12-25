cmake_minimum_required(VERSION 3.10)
project(Pianow VERSION 0.1 LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_TESTING off)
add_subdirectory(rtmidi)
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
add_executable(Pianow src/main.cpp resources.qrc)
target_link_libraries(Pianow PianowLib)
install(TARGETS Pianow DESTINATION bin)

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
