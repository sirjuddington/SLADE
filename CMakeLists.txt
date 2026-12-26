cmake_minimum_required(VERSION 3.15) # Minimum CMake 3.15 for precompiled header support

# Build options
# (BUILD_WX must be defined before project(), since vcpkg manifest install runs during project())
option(NO_LUA "Disable Lua/Scripting features to reduce compile time" OFF)
option(BUILD_PK3 "Build the SLADE pk3 file from dist/res" ON)
option(BUILD_WX "Download and build wxWidgets instead of using system-installed libs" OFF)
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(BUILD_MAP_SCRIPT_CLI "Build the standalone Lua map-script runner" ON)
option(BUILD_MAP_SCRIPT_CLI_TESTS "Build the standalone Lua map-script regression tests" OFF)

# Skip the vcpkg wxwidgets package (the 'system-wx' default feature) when building wxWidgets ourselves
if (BUILD_WX)
	set(VCPKG_MANIFEST_NO_DEFAULT_FEATURES ON)
endif ()

project(SLADE VERSION 3.2.0)

# Additional cmake modules
list(APPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake)

# Release build by default
if (NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE "RelWithDebInfo")
endif ()

# c++20 is required to compile
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

# Enable AddressSanitizer if requested
if (ENABLE_ASAN)
	add_compile_options(-fsanitize=address)
	add_link_options(-fsanitize=address)
	add_compile_definitions(_DISABLE_VECTOR_ANNOTATION _DISABLE_STRING_ANNOTATION _DISABLE_OPTIONAL_ANNOTATION)
endif ()

if (BUILD_WX)
	set(wxWidgets_USE_STATIC 1)
	set(wxBUILD_SHARED OFF)
	set(wxUSE_LIBPNG sys)
	if (MSVC)
		# Use static runtime on Windows
		set(wxBUILD_USE_STATIC_RUNTIME ON)
		set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
	endif ()

	include(FetchContent)
	FetchContent_Declare(
		wxWidgets
		GIT_REPOSITORY https://github.com/wxWidgets/wxWidgets.git
		#GIT_TAG 68cef639a55be406e764015787c90169ac888135 # master as of 2026-07-07
		GIT_TAG v3.4.0
	)
	FetchContent_GetProperties(wxwidgets)
	FetchContent_MakeAvailable(wxwidgets)
endif ()

# Git revision string (shown as global::sc_rev), eg. from `git describe`
if (GIT_DESCRIPTION)
	add_compile_definitions(GIT_DESCRIPTION="${GIT_DESCRIPTION}")
endif ()

add_subdirectory(src)

if (BUILD_PK3)
	add_subdirectory(dist)
endif (BUILD_PK3)

if (TARGET slade-map-script AND TARGET pk3)
	add_dependencies(slade-map-script pk3)
endif ()

if (BUILD_MAP_SCRIPT_CLI_TESTS)
	if (NOT BUILD_MAP_SCRIPT_CLI OR NO_LUA)
		message(WARNING "BUILD_MAP_SCRIPT_CLI_TESTS requires BUILD_MAP_SCRIPT_CLI with Lua enabled")
	else ()
		include(CTest)
		if (BUILD_TESTING)
			add_subdirectory(tests)
		endif ()
	endif ()
endif ()
