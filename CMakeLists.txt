cmake_minimum_required(VERSION 3.11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if (POLICY CMP0074)
  cmake_policy(SET CMP0074 NEW)
endif()
if (POLICY CMP0148)
  cmake_policy(SET CMP0148 OLD)
endif()
if (POLICY CMP0167)
  cmake_policy(SET CMP0167 NEW)
endif()

list(INSERT CMAKE_MODULE_PATH 0 "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# options
option(CODE "Build primary libraries" ON)
option(EXAMPLES "Build example executables." ON)
option(PYTHON_BINDINGS "Build python bindings for libraries" ON)
option(USE_WERROR "Use more strict compile flags" OFF)
option(BUILD_STATIC "Use this option to build the library STATIC" OFF)

set(BUILD_TYPE SHARED)
if(BUILD_STATIC)
  set(BUILD_TYPE STATIC)
endif()

if(NOT DEFINED DOC)
  set(DOC OFF CACHE STRING
   "The documentation type to generate." FORCE)
endif()

# disable base languages
unset(PROJECT_LANGUAGES)

if(${CODE})
  set(PROJECT_LANGUAGES ${PROJECT_LANGUAGES} C CXX)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)

  if(NOT DEFINED USE_WERROR OR "${USE_WERROR}" STREQUAL "")
    set(USE_WERROR OFF)
  endif()

  if(${USE_WERROR} AND NOT DEFINED MSVC)
    set(WALL "-Wall -Wno-strict-aliasing -Wno-unused-function -Wno-pragmas")
    set(WERROR "-Werror")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${WALL} ${WERROR}")
    message(STATUS "CompileFlags: ${CMAKE_CXX_FLAGS}")
  endif()
  if(DEFINED WIN32)
    ADD_DEFINITIONS(-D_WIN32_WINNT=0x0A00)
    ADD_DEFINITIONS(-DBOOST_ALL_NO_LIB)
  endif()

endif()

project(ur_rtde VERSION 1.6.2 LANGUAGES ${PROJECT_LANGUAGES})
set(PROJECT_VERSION_SUFFIX "") # alpha/beta/rc, e.g. "-rc0"
set(PROJECT_VERSION "${PROJECT_VERSION}${PROJECT_VERSION_SUFFIX}")
set(PROJECT_AUTHOR "Anders Prier Lindvig")
set(PROJECT_COPYRIGHT "2026")
set(PROJECT_MAIL "anpl@mmmi.sdu.dk")

if(${CODE})
  set(Boost_USE_MULTITHREAD ON)
  # Check if the conan file exist to find the dependencies
  if (EXISTS ${CMAKE_BINARY_DIR}/conanbuildinfo.cmake)
    include(${CMAKE_BINARY_DIR}/conanbuildinfo.cmake)
    conan_basic_setup(NO_OUTPUT_DIRS KEEP_RPATHS SKIP_STD TARGETS)
    set(Boost_USE_STATIC_LIBS ON)
    set(Boost_ADDITIONAL_VERSIONS 1.75.0)
  endif()
  find_package(Boost REQUIRED COMPONENTS system program_options)
  find_package(Threads)

  # urcl - universal robots client library
  include(FetchContent)
  FetchContent_Declare(
    ur_client_library
    GIT_REPOSITORY https://github.com/UniversalRobots/Universal_Robots_Client_Library.git
    GIT_TAG        master
  )
  FetchContent_MakeAvailable(ur_client_library)

  if(${PYTHON_BINDINGS})
    # This is required to find python site-packages for installation of ur_rtde python bindings.
    if(NOT PYBIND11_PYTHON_VERSION)
      set(PYBIND11_PYTHON_VERSION "" CACHE STRING "Python version to use for compiling modules")
    endif()
    set(Python_ADDITIONAL_VERSIONS 3.11 3.10 3.9 3.8 3.7 3.6 3.5 3.4)
    find_package(PythonLibsNew ${PYBIND11_PYTHON_VERSION} REQUIRED)

    if(${CMAKE_VERSION} VERSION_LESS 3.11)
      # pybind11 must be found from submodule
      add_subdirectory(pybind11)
    else()
      # Get pybind11 with FetchContent
      include(FetchContent)

      FetchContent_Declare(
     pybind11-src
     GIT_REPOSITORY https://github.com/pybind/pybind11.git
     GIT_TAG        v3.0.1
   )
      if(${CMAKE_VERSION} VERSION_LESS 3.14)
        macro(FetchContent_MakeAvailable NAME)
          FetchContent_GetProperties(${NAME})
          if(NOT ${NAME}_POPULATED)
            FetchContent_Populate(${NAME})
            add_subdirectory(${${NAME}_SOURCE_DIR} ${${NAME}_BINARY_DIR})
          endif()
        endmacro()
      endif()
      FetchContent_MakeAvailable(pybind11-src)
    endif()

  endif()
endif()

set(LIB_SOURCE_FILES
  src/robot_state.cpp
  src/rtde.cpp
  src/dashboard_client.cpp
  src/dashboard_enums.cpp
  src/script_client.cpp
  #src/rtde_control_interface.cpp
  src/rtde_receive_interface.cpp
  #src/rtde_io_interface.cpp
  src/rtde_log_handler.cpp
  src/robotiq_gripper.cpp)

set(LIB_HEADER_FILES
  include/ur_rtde/rtde.h
  include/ur_rtde/rtde_utility.h
  include/ur_rtde/dashboard_enums.h
  include/ur_rtde/dashboard_client.h
  include/ur_rtde/robot_state.h
  include/ur_rtde/script_client.h
  #include/ur_rtde/rtde_control_interface.h
  #include/ur_rtde/rtde_control_interface_doc.h
  include/ur_rtde/rtde_receive_interface.h
  include/ur_rtde/rtde_receive_interface_doc.h
  #include/ur_rtde/rtde_io_interface.h
  #include/ur_rtde/rtde_io_interface_doc.h
  include/ur_rtde/robotiq_gripper.h
  include/ur_rtde/thread_utility.h)

if(NOT DOC STREQUAL "OFF")
  add_subdirectory(doc)
endif()

if(${CODE})
  include(GenerateExportHeader)

  # Write the rtde_control script to a header file
  file(READ scripts/rtde_control.script RTDE_CONTROL_SCRIPT)
  set(header "const std::string NEW_LINE= \"\\n\"; const std::string QUOTATION = \"\\\"\"; std::string UR_SCRIPT = \"")
  string(REGEX REPLACE "\"" "\"+QUOTATION+\"" FILEVAR ${RTDE_CONTROL_SCRIPT})
  string(REGEX REPLACE "\\\n" "\" + NEW_LINE  + \n\"" FILEVAR ${FILEVAR})
  set(end "\";")
  file(WRITE include/ur_rtde/rtde_control_script.h "${header}${FILEVAR}${end}")

  add_library(rtde ${BUILD_TYPE} ${LIB_SOURCE_FILES})
  target_include_directories(rtde
   PUBLIC
   $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
   $<INSTALL_INTERFACE:include>)
  target_link_libraries(rtde PUBLIC
   ${CMAKE_THREAD_LIBS_INIT}
   ${Boost_SYSTEM_LIBRARY}
   ${Boost_PROGRAM_OPTIONS_LIBRARY}
   ur_client_library::urcl)

  set_target_properties(rtde PROPERTIES
   VERSION ${PROJECT_VERSION}
   SOVERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})

  add_library(ur_rtde::rtde ALIAS rtde)

  if(${PYTHON_BINDINGS})
    # pybind11_add_module(rtde_control SHARED src/rtde_python_bindings.cpp)
    # target_link_libraries(rtde_control PUBLIC
    # ur_rtde::rtde
    # ${CMAKE_THREAD_LIBS_INIT}
    # ur_client_library::urcl
    # pybind11::pybind11)
    # target_compile_definitions(rtde_control PUBLIC rtde_EXPORTS)

    pybind11_add_module(rtde_receive SHARED src/rtde_python_bindings.cpp)
    target_link_libraries(rtde_receive PUBLIC
    ur_rtde::rtde
    ur_client_library::urcl
    pybind11::pybind11)
    target_compile_definitions(rtde_receive PUBLIC rtde_EXPORTS)

    # pybind11_add_module(rtde_io SHARED src/rtde_python_bindings.cpp)
    # target_link_libraries(rtde_io PUBLIC
    #  rtde
    #  ur_client_library::urcl
    #  pybind11::pybind11
    # )
    # target_compile_definitions(rtde_io PUBLIC rtde_EXPORTS)

    pybind11_add_module(script_client SHARED src/rtde_python_bindings.cpp)
    target_link_libraries(script_client PUBLIC
      ur_rtde::rtde
      pybind11::pybind11
    )
    target_compile_definitions(script_client PUBLIC rtde_EXPORTS)

    pybind11_add_module(dashboard_client SHARED src/rtde_python_bindings.cpp)
    target_link_libraries(dashboard_client PUBLIC
      ur_rtde::rtde
      ${Boost_SYSTEM_LIBRARY}
      pybind11::pybind11
    )
    target_compile_definitions(dashboard_client PUBLIC rtde_EXPORTS)

  endif()

  if(${EXAMPLES})
    # add_executable(servoj_example examples/cpp/servoj_example.cpp)
    # target_link_libraries(servoj_example PRIVATE ur_rtde::rtde)

    # add_executable(forcemode_example examples/cpp/forcemode_example.cpp)
    # target_link_libraries(forcemode_example PRIVATE ur_rtde::rtde)

    # add_executable(speedj_example examples/cpp/speedj_example.cpp)
    # target_link_libraries(speedj_example PRIVATE ur_rtde::rtde)

    # add_executable(movej_path_with_blend_example examples/cpp/movej_path_with_blend_example.cpp)
    # target_link_libraries(movej_path_with_blend_example ur_rtde::rtde)

    # add_executable(io_example examples/cpp/io_example.cpp)
    # target_link_libraries(io_example PRIVATE ur_rtde::rtde)

    # add_executable(move_async_example examples/cpp/move_async_example.cpp)
    # target_link_libraries(move_async_example PRIVATE ur_rtde::rtde)

    # add_executable(move_path_async_example examples/cpp/move_path_async_example.cpp)
    # target_link_libraries(move_path_async_example PRIVATE ur_rtde::rtde)

    # add_executable(robotiq_gripper_example examples/cpp/robotiq_gripper_example.cpp)
    # target_link_libraries(robotiq_gripper_example PRIVATE ur_rtde::rtde)

    # add_executable(move_until_contact_example examples/cpp/move_until_contact.cpp)
    # target_link_libraries(move_until_contact_example PRIVATE ur_rtde::rtde)

    add_executable(record_data_example examples/cpp/record_data_example.cpp)
    target_link_libraries(record_data_example PRIVATE ur_rtde::rtde)

    # add_executable(realtime_control_example examples/cpp/realtime_control_example.cpp)
    # target_link_libraries(realtime_control_example PRIVATE ur_rtde::rtde)

    # add_executable(contact_detection_example examples/cpp/contact_detection_example.cpp)
    # target_link_libraries(contact_detection_example PRIVATE ur_rtde::rtde)

    if (UNIX)
      find_package(Curses)
      if(Curses_FOUND)
        add_executable(jog_example examples/cpp/jog_example.cpp)
        target_link_libraries(jog_example PRIVATE ur_rtde::rtde ${CURSES_LIBRARY})
        set_target_properties(jog_example
     PROPERTIES
     RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
     )
        add_executable(ur_rtde::jog_example ALIAS jog_example)
      endif()
    endif (UNIX)

    #set_target_properties(servoj_example forcemode_example speedj_example movej_path_with_blend_example io_example move_async_example move_path_async_example robotiq_gripper_example move_until_contact_example record_data_example realtime_control_example contact_detection_example
    set_target_properties(record_data_example 
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
    )
  endif()

  generate_export_header(rtde EXPORT_FILE_NAME ${CMAKE_CURRENT_SOURCE_DIR}/include/ur_rtde/rtde_export.h)

  if(${EXAMPLES})
    # add_executable(ur_rtde::servoj_example ALIAS servoj_example)
    # add_executable(ur_rtde::forcemode_example ALIAS forcemode_example)
    # add_executable(ur_rtde::speedj_example ALIAS speedj_example)
    # add_executable(ur_rtde::movej_path_with_blend_example ALIAS movej_path_with_blend_example)
    # add_executable(ur_rtde::io_example ALIAS io_example)
    # add_executable(ur_rtde::move_async_example ALIAS move_async_example)
    # add_executable(ur_rtde::move_path_async_example ALIAS move_path_async_example)
    # add_executable(ur_rtde::robotiq_gripper_example ALIAS robotiq_gripper_example)
    # add_executable(ur_rtde::move_until_contact_example ALIAS move_until_contact_example)
    add_executable(ur_rtde::record_data_example ALIAS record_data_example)
    # add_executable(ur_rtde::realtime_control_example ALIAS realtime_control_example)
  endif()

  if (CMAKE_COMPILER_IS_GNUCXX)
    # Give error in Linux if library is not fully linked (like Windows)
    set_target_properties(rtde PROPERTIES LINK_FLAGS -Wl,--no-undefined)
  endif()

  if(NOT DEFINED LIB_INSTALL_DIR)
    set(LIB_INSTALL_DIR "lib")
  endif()
  if(NOT DEFINED BIN_INSTALL_DIR)
    set(BIN_INSTALL_DIR "bin")
  endif()
  if(NOT DEFINED INCLUDE_INSTALL_DIR)
    set(INCLUDE_INSTALL_DIR "include")
  else()
    set(INCLUDE_INSTALL_DIR "${INCLUDE_INSTALL_DIR}")
  endif()

  install(TARGETS rtde urcl
   EXPORT RTDETargets
   LIBRARY DESTINATION ${LIB_INSTALL_DIR} COMPONENT ur_rtde_lib
   ARCHIVE DESTINATION ${LIB_INSTALL_DIR} COMPONENT ur_rtde_lib
   RUNTIME DESTINATION ${BIN_INSTALL_DIR} COMPONENT ur_rtde_lib
   INCLUDES DESTINATION ${INCLUDE_INSTALL_DIR}
   )
  if(${PYTHON_BINDINGS})
    #install(TARGETS rtde_control rtde_receive rtde_io dashboard_client script_client
    install(TARGETS rtde_receive
    DESTINATION ${PYTHON_SITE_PACKAGES}
    COMPONENT ur_rtde-python)
  endif()

  # Install ur_rtde headers
  install(
   FILES
   ${LIB_HEADER_FILES}
   "${CMAKE_CURRENT_SOURCE_DIR}/include/ur_rtde/rtde_export.h"
   DESTINATION ${INCLUDE_INSTALL_DIR}/ur_rtde
   COMPONENT ur_rtde_dev
 )

  include(CMakePackageConfigHelpers)
  write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/ur_rtde/ur_rtdeConfigVersion.cmake"
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY AnyNewerVersion
 )
  export(EXPORT RTDETargets
  FILE "${CMAKE_CURRENT_BINARY_DIR}/ur_rtde/ur_rtdeTargets.cmake"
  NAMESPACE ur_rtde::
 )
  configure_file(cmake/ur_rtdeConfig.cmake
  "${CMAKE_CURRENT_BINARY_DIR}/ur_rtde/ur_rtdeConfig.cmake"
  COPYONLY
 )
  configure_file(cmake/ur_rtdeBuildConfig.cmake.in
  "${CMAKE_CURRENT_BINARY_DIR}/ur_rtde/ur_rtdeBuildConfig.cmake" @ONLY
 )
  install(EXPORT RTDETargets
  FILE ur_rtdeTargets.cmake
  NAMESPACE ur_rtde::
  DESTINATION ${LIB_INSTALL_DIR}/cmake/ur_rtde
  COMPONENT ur_rtde_cmake
 )
  install(
  FILES cmake/ur_rtdeConfig.cmake
  "${CMAKE_CURRENT_BINARY_DIR}/ur_rtde/ur_rtdeConfigVersion.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/ur_rtde/ur_rtdeBuildConfig.cmake"
  DESTINATION ${LIB_INSTALL_DIR}/cmake/ur_rtde
  COMPONENT ur_rtde_cmake
 )
endif()
