# This subdirectory only contributes targets when Python bindings are enabled.
if(NOT PYTHON_BINDINGS)
	return()
endif()

# CMake changed the Python development component name in 3.18.
if(CMAKE_VERSION VERSION_LESS 3.18)
	set(PYTHON_DEVELOPMENT_COMPONENT Development)
else()
	set(PYTHON_DEVELOPMENT_COMPONENT Development.Module)
endif()

# Discover Python and load nanobind (from pip/venv or FetchContent fallback).
find_package(Python COMPONENTS Interpreter ${PYTHON_DEVELOPMENT_COMPONENT} REQUIRED)
include(${PROJECT_SOURCE_DIR}/cmake/LoadNanoBind.cmake)

# Resolve where Python extension modules should be installed.
set(PYTHON_SITE_PACKAGES "${Python_SITEARCH}")
if(NOT PYTHON_SITE_PACKAGES)
	set(PYTHON_SITE_PACKAGES "${Python_SITELIB}")
endif()
if(NOT PYTHON_SITE_PACKAGES)
	execute_process(
		COMMAND "${Python_EXECUTABLE}" -c "import sysconfig; print(sysconfig.get_path('platlib'))"
		OUTPUT_VARIABLE PYTHON_SITE_PACKAGES
		OUTPUT_STRIP_TRAILING_WHITESPACE
	)
endif()
if(NOT PYTHON_SITE_PACKAGES)
	set(PYTHON_SITE_PACKAGES ".")
endif()

# Keep extension modules and generated stubs together so setuptools can pick
# them up directly when it points CMake at a wheel staging directory.
set(UR_RTDE_PYTHON_ARTIFACT_DIR "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")
if(NOT UR_RTDE_PYTHON_ARTIFACT_DIR)
	set(UR_RTDE_PYTHON_ARTIFACT_DIR "${CMAKE_CURRENT_BINARY_DIR}")
endif()

# Helper to create one nanobind module with shared include/link settings.
function(add_ur_rtde_nanobind_module target_name)
	set(module_sources "")
	# Normalize relative paths because this file lives in a subdirectory.
	foreach(source_file IN LISTS ARGN)
		if(IS_ABSOLUTE "${source_file}")
			list(APPEND module_sources "${source_file}")
		else()
			list(APPEND module_sources "${PROJECT_SOURCE_DIR}/${source_file}")
		endif()
	endforeach()

	# NOMINSIZE avoids nanobind's default size-optimized setting for wrappers.
	nanobind_add_module(${target_name} NOMINSIZE ${module_sources})
	set_target_properties(${target_name} PROPERTIES
		LIBRARY_OUTPUT_DIRECTORY "${UR_RTDE_PYTHON_ARTIFACT_DIR}"
		RUNTIME_OUTPUT_DIRECTORY "${UR_RTDE_PYTHON_ARTIFACT_DIR}")
	target_include_directories(${target_name}
		PUBLIC ${Boost_INCLUDE_DIRS}
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
		$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}>
		$<INSTALL_INTERFACE:include>)
	target_link_libraries(${target_name} PRIVATE
		${Boost_SYSTEM_LIBRARY}
		${Boost_THREAD_LIBRARY}
		${CMAKE_THREAD_LIBS_INIT})
	target_compile_definitions(${target_name} PRIVATE rtde_EXPORTS)
	target_compile_features(${target_name} PRIVATE cxx_std_17)
endfunction()

# Generate a .pyi file for each nanobind module into the same directory as the
# compiled extension so both pip wheels and plain CMake installs include it.
function(add_ur_rtde_nanobind_stub module_name)
	set(stub_file "${UR_RTDE_PYTHON_ARTIFACT_DIR}/${module_name}.pyi")
	nanobind_add_stub(${module_name}_stub
		MODULE ${module_name}
		OUTPUT "${stub_file}"
		PYTHON_PATH "${UR_RTDE_PYTHON_ARTIFACT_DIR}"
		DEPENDS ${module_name})
	install(FILES "${stub_file}"
		DESTINATION ${PYTHON_SITE_PACKAGES}
		COMPONENT ur_rtde-python)
endfunction()

# Build each Python module from shared core sources and module-specific bindings.
add_ur_rtde_nanobind_module(rtde_control ${LIB_SOURCE_FILES} ${LIB_HEADER_FILES} ${LIB_URCL_HEADER_FILES} ${PROJECT_SOURCE_DIR}/python/rtde_control_bindings.cpp)
add_ur_rtde_nanobind_module(rtde_receive ${LIB_SOURCE_FILES} ${LIB_HEADER_FILES} ${LIB_URCL_HEADER_FILES} ${PROJECT_SOURCE_DIR}/python/rtde_receive_bindings.cpp)
add_ur_rtde_nanobind_module(rtde_io ${LIB_SOURCE_FILES} ${LIB_HEADER_FILES} ${LIB_URCL_HEADER_FILES} ${PROJECT_SOURCE_DIR}/python/rtde_io_bindings.cpp)
add_ur_rtde_nanobind_module(script_client ${LIB_SOURCE_FILES} ${LIB_HEADER_FILES} ${LIB_URCL_HEADER_FILES} ${PROJECT_SOURCE_DIR}/python/script_client_bindings.cpp)
add_ur_rtde_nanobind_module(dashboard_client ${LIB_SOURCE_FILES} ${LIB_HEADER_FILES} ${LIB_URCL_HEADER_FILES} ${PROJECT_SOURCE_DIR}/python/dashboard_client_bindings.cpp)

add_ur_rtde_nanobind_stub(rtde_control)
add_ur_rtde_nanobind_stub(rtde_receive)
add_ur_rtde_nanobind_stub(rtde_io)
add_ur_rtde_nanobind_stub(script_client)
add_ur_rtde_nanobind_stub(dashboard_client)

# Install extension modules into Python's site-packages for this environment.
install(TARGETS rtde_control rtde_receive rtde_io dashboard_client script_client
	LIBRARY DESTINATION ${PYTHON_SITE_PACKAGES}
	RUNTIME DESTINATION ${PYTHON_SITE_PACKAGES}
	COMPONENT ur_rtde-python)
