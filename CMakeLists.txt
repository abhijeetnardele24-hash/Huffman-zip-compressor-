cmake_minimum_required(VERSION 3.25)

project(HuffZipPro VERSION 0.1.0 LANGUAGES CXX)

option(HUFFZIP_BUILD_TESTS "Build HuffZip Pro unit tests" ON)
option(HUFFZIP_BUILD_GUI "Build the Qt desktop application when Qt6 is available" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(huffzip_core
    src/core/CodeTrie.cpp
    src/core/MinHeap.cpp
    src/core/HuffmanTree.cpp
    src/core/SplayTree.cpp
    src/core/FileHandler.cpp
    src/core/RleCodec.cpp
    src/controller/CompressionController.cpp
)

target_include_directories(huffzip_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(huffzip_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(huffzip_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(huffzip_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(huffzip_cli src/main.cpp)
target_link_libraries(huffzip_cli PRIVATE huffzip_core)

if(HUFFZIP_BUILD_GUI)
    find_package(Qt6 QUIET COMPONENTS Widgets Concurrent Charts)
    if(Qt6_FOUND)
        set(CMAKE_AUTOMOC ON)
        set(CMAKE_AUTOUIC ON)
        set(CMAKE_AUTORCC ON)

        add_executable(huffzip_gui
            src/gui_main.cpp
            src/gui/gui_resources.qrc
            src/gui/MainWindow.cpp
            src/gui/FilePanel.cpp
            src/gui/StatsPanel.cpp
            src/gui/CodeTableWidget.cpp
            src/gui/RatioChartWidget.cpp
            src/gui/HistoryPanel.cpp
            src/gui/StepControlPanel.cpp
            src/gui/TreeVisualizerWidget.cpp
            src/gui/AnimationEngine.cpp
            src/gui/EncodingVisualizerWidget.cpp
        )

        target_include_directories(huffzip_gui
            PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src
        )

        target_link_libraries(huffzip_gui
            PRIVATE
                huffzip_core
                Qt6::Widgets
                Qt6::Concurrent
                Qt6::Charts
        )

        target_compile_features(huffzip_gui PRIVATE cxx_std_17)

        if(MSVC)
            target_compile_options(huffzip_gui PRIVATE /W4 /permissive-)
        else()
            target_compile_options(huffzip_gui PRIVATE -Wall -Wextra -Wpedantic)
        endif()

        if(COMMAND qt_finalize_executable)
            qt_finalize_executable(huffzip_gui)
        endif()
    else()
        message(STATUS "Qt6 Widgets/Concurrent/Charts not found; skipping huffzip_gui target.")
    endif()
endif()

if(HUFFZIP_BUILD_TESTS)
    include(CTest)
    enable_testing()
    add_subdirectory(tests)
endif()
