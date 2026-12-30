cmake_minimum_required(VERSION 3.16)
project(beam_line LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Geant4 REQUIRED ui_all vis_all)

add_executable(beam-line
  src/beam-line.cpp
  src/ActionInitialization.cc
  src/DetectorConstruction.cc
  src/EventAction.cc
  src/PrimaryGeneratorAction.cc
  src/RunAction.cc
  src/SteppingAction.cc
)
target_compile_features(beam-line PRIVATE cxx_std_17)
target_include_directories(beam-line PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(beam-line PRIVATE ${Geant4_LIBRARIES})

# Garfield++ is installed separately from Geant4.
find_path(GARFIELD_INCLUDE_DIR Garfield/MediumMagboltz.hh
  HINTS ENV GARFIELD_HOME
  PATH_SUFFIXES Include include)
find_library(GARFIELD_LIBRARY NAMES Garfield garfield
  HINTS ENV GARFIELD_HOME
  PATH_SUFFIXES lib Lib)
if(NOT GARFIELD_INCLUDE_DIR OR NOT GARFIELD_LIBRARY)
  message(FATAL_ERROR "Garfield++ headers and library are required to build glow_sim")
endif()

add_executable(glow_sim src/glow_sim.cpp)
target_compile_features(glow_sim PRIVATE cxx_std_17)
target_include_directories(glow_sim PRIVATE ${GARFIELD_INCLUDE_DIR})
target_link_libraries(glow_sim PRIVATE ${GARFIELD_LIBRARY})

foreach(script init_vis.mac run1.mac vis.mac)
  configure_file(${PROJECT_SOURCE_DIR}/${script} ${PROJECT_BINARY_DIR}/${script} COPYONLY)
endforeach()
