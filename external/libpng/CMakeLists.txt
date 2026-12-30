cmake_minimum_required(VERSION 3.16...3.24 FATAL_ERROR)

include(FetchContent)

option(TOMATO_DEP_LIBPNG_USE_SYSTEM "Prefer system provided libpng" OFF)

if (TOMATO_DEP_LIBPNG_USE_SYSTEM)
	if (NOT TARGET PNG::PNG)
		cmake_minimum_required(VERSION 3.24 FATAL_ERROR)
		find_package(PNG CONFIG GLOBAL QUIET)
	endif()

	if (NOT TARGET PNG::PNG)
		find_package(PkgConfig)
		if (PKG_CONFIG_FOUND)
			pkg_check_modules(libpng_PKG IMPORTED_TARGET GLOBAL libpng)

			if (TARGET PkgConfig::libpng_PKG)
				add_library(PNG::PNG ALIAS PkgConfig::libpng_PKG)
			endif()
		endif()
	endif()

	if (TARGET PNG::PNG)
		message(STATUS "found PNG::PNG")
	endif()
endif()

if (NOT TARGET PNG::PNG)
	set(PNG_SHARED OFF CACHE BOOL "" FORCE)
	set(PNG_STATIC ON CACHE BOOL "" FORCE)
	set(PNG_TESTS OFF CACHE BOOL "" FORCE)

	FetchContent_Declare(libpng
		GIT_REPOSITORY https://github.com/pnggroup/libpng
		GIT_TAG v1.6.59 # latest 29-12-2026
		GIT_SHALLOW TRUE
	)
	FetchContent_MakeAvailable(libpng)

	add_library(PNG::PNG ALIAS png_static)
endif()

