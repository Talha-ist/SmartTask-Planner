
cmake_minimum_required(VERSION 3.21)

project(SmartTaskQt VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(
    "$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/W4>"
  )
else()
  add_compile_options(
    "$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>"
  )
endif()

# Existing C++ backend
file(GLOB BACKEND CONFIGURE_DEPENDS
  backend/*.cpp
  backend/*.h
)

add_library(planner_core STATIC ${BACKEND})
target_include_directories(planner_core PUBLIC backend)

# Qt GUI Application
option(BUILD_QT_GUI "Build the Qt Widgets application" ON)

if(BUILD_QT_GUI)

  find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)

  qt_add_executable(SmartTaskPlanner WIN32
    frontend/main.cpp
    resources/resources.qrc
  )

  set_target_properties(SmartTaskPlanner PROPERTIES
    AUTORCC ON
  )


  # Windows application icon
  if(MINGW)
    enable_language(RC)

    set(ICON_OBJECT
      "${CMAKE_CURRENT_BINARY_DIR}/app_icon.o"
    )

    add_custom_command(
      OUTPUT "${ICON_OBJECT}"

      COMMAND "${CMAKE_RC_COMPILER}"
      -J rc
      -O coff
      -i app.rc
      -o "${ICON_OBJECT}"

      WORKING_DIRECTORY
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"

      DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/app.rc"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/app_icon.ico"

      VERBATIM
    )

    set_source_files_properties(
      "${ICON_OBJECT}"
      PROPERTIES
        GENERATED TRUE
        EXTERNAL_OBJECT TRUE
    )

    target_sources(
      SmartTaskPlanner PRIVATE "${ICON_OBJECT}"
    )

  elseif(WIN32)
    enable_language(RC)
    target_sources(
      SmartTaskPlanner PRIVATE resources/app.rc
    )
  endif()

  target_compile_definitions(SmartTaskPlanner PRIVATE QT_NO_KEYWORDS)

  target_link_libraries(SmartTaskPlanner PRIVATE
    planner_core
    Qt6::Widgets
  )

endif()

# Backend Testing
include(CTest)

if(BUILD_TESTING)

  file(GLOB CORE_TESTS CONFIGURE_DEPENDS tests/test_*.cpp)

  foreach(source IN LISTS CORE_TESTS)

    get_filename_component(name ${source} NAME_WE)

    add_executable(${name} ${source})

    target_link_libraries(${name} PRIVATE planner_core)

    if(MSVC)
      target_compile_options(${name} PRIVATE /UNDEBUG)
    else()
      target_compile_options(${name} PRIVATE -UNDEBUG)
    endif()

    if(name STREQUAL "test_storage")

      add_test(NAME ${name} COMMAND ${name}
        "${CMAKE_CURRENT_BINARY_DIR}/storage-test-data")

    elseif(name STREQUAL "test_planner_views")

      add_test(NAME ${name} COMMAND ${name}
        "${CMAKE_CURRENT_BINARY_DIR}/views-test-data"
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/legacy_sample.json")

    else()

      add_test(NAME ${name} COMMAND ${name})

    endif()

  endforeach()

endif()
