cmake_minimum_required(VERSION 3.16)
project(MovieGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)          # lets Qt generate code for signals/slots (Q_OBJECT)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

# The tested backend: all data structures, algorithms and the system class.
set(CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../src)
set(CORE_SOURCES
    ${CORE_DIR}/AVLTree.cpp
    ${CORE_DIR}/CSVParser.cpp
    ${CORE_DIR}/Graph.cpp
    ${CORE_DIR}/HashTable.cpp
    ${CORE_DIR}/LinkedList.cpp
    ${CORE_DIR}/Movie.cpp
    ${CORE_DIR}/MovieAlgorithms.cpp
    ${CORE_DIR}/MovieRecommendationSystem.cpp
    ${CORE_DIR}/MovieStore.cpp
    ${CORE_DIR}/Queue.cpp
    ${CORE_DIR}/Stack.cpp
    ${CORE_DIR}/StringUtils.cpp
    ${CORE_DIR}/UserProfile.cpp
)

# The GUI.
set(GUI_SOURCES
    main.cpp
    MainWindow.cpp
    LoginPage.cpp
    HomePage.cpp
    BrowsePage.cpp
    MovieGrid.cpp
    MovieDetailsDialog.cpp
    PosterArt.cpp
    PosterLoader.cpp
    MoviePicker.cpp
    ListPage.cpp
    ConnectionPage.cpp
    ActorPage.cpp
    CataloguePage.cpp
    BenchmarkPage.cpp
)

add_executable(MovieGUI ${GUI_SOURCES} ${CORE_SOURCES})
target_include_directories(MovieGUI PRIVATE ${CORE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(MovieGUI PRIVATE Qt6::Widgets Qt6::Network)
