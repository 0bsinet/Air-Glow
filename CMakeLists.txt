cmake_minimum_required(VERSION 3.16)
project(beam_line LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Geant4 REQUIRED ui_all vis_all)

file(GLOB B1_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cc)

add_executable(beam-line beam-line.cpp ${B1_SOURCES})
target_compile_features(beam-line PRIVATE cxx_std_17)
target_include_directories(beam-line PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(beam-line PRIVATE ${Geant4_LIBRARIES})

foreach(script init_vis.mac run1.mac run2.mac vis.mac)
  configure_file(${PROJECT_SOURCE_DIR}/${script} ${PROJECT_BINARY_DIR}/${script} COPYONLY)
endforeach()
