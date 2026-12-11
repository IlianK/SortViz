cmake_minimum_required(VERSION 3.5)

project(SortViz VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Require only the Qt Widgets module ---
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Sorting algorithms (Qt Core only), shared by the app and the tests
set(ALGORITHM_SOURCES
    algorithms/algorithm.cpp
    algorithms/algorithm.h
    algorithms/algorithmregistry.cpp
    algorithms/algorithmregistry.h
    algorithms/bubblesort.cpp
    algorithms/bubblesort.h
    algorithms/insertionsort.cpp
    algorithms/insertionsort.h
    algorithms/quicksort.cpp
    algorithms/quicksort.h
    algorithms/mergesort.cpp
    algorithms/mergesort.h
    algorithms/heapsort.cpp
    algorithms/heapsort.h
    algorithms/selectionsort.cpp
    algorithms/selectionsort.h
    algorithms/cocktailshakersort.cpp
    algorithms/cocktailshakersort.h
    algorithms/gnomesort.cpp
    algorithms/gnomesort.h
    algorithms/shellsort.cpp
    algorithms/shellsort.h
    algorithms/bitonicsort.cpp
    algorithms/bitonicsort.h
    algorithms/bogosort.cpp
    algorithms/bogosort.h
    algorithms/radixsort_lsd.cpp
    algorithms/radixsort_lsd.h
    algorithms/radixsort_msd.cpp
    algorithms/radixsort_msd.h
)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    sortvisualizer.cpp
    sortvisualizer.h
    soundengine.cpp
    soundengine.h
    codeview.cpp
    codeview.h
    codedrawer.cpp
    codedrawer.h
    raceview.cpp
    raceview.h
    sorttimer.cpp
    sorttimer.h
    ${ALGORITHM_SOURCES}
    resources/resource.qrc
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(SortViz
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
else()
    add_executable(SortViz
        ${PROJECT_SOURCES}
    )
endif()

target_link_libraries(SortViz PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

# Sound is optional: built only when Qt Multimedia is installed
find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS Multimedia)
if(Qt${QT_VERSION_MAJOR}Multimedia_FOUND)
    target_link_libraries(SortViz PRIVATE Qt${QT_VERSION_MAJOR}::Multimedia)
    target_compile_definitions(SortViz PRIVATE SORTVIZ_HAS_SOUND)
    message(STATUS "Qt Multimedia found: sound enabled")
else()
    message(STATUS "Qt Multimedia not found: building without sound")
endif()

set_target_properties(SortViz PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(SortViz)
endif()

# --- Tests: cmake --build <dir> && ctest --test-dir <dir> --output-on-failure ---
option(SORTVIZ_BUILD_TESTS "Build the algorithm correctness tests" ON)
if(SORTVIZ_BUILD_TESTS)
    enable_testing()
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)
    add_executable(tst_algorithms tests/tst_algorithms.cpp sorttimer.cpp sorttimer.h ${ALGORITHM_SOURCES})
    target_include_directories(tst_algorithms PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tst_algorithms PRIVATE
        Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tst_algorithms COMMAND tst_algorithms)
endif()
