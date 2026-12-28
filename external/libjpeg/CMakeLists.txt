cmake_minimum_required(VERSION 3.18...3.24 FATAL_ERROR)

include(FetchContent)

option(TOMATO_DEP_LIBJPEG_USE_SYSTEM "Prefer system provided libjpeg" OFF)

if (TOMATO_DEP_LIBJPEG_USE_SYSTEM)
	if (NOT TARGET JPEG::JPEG)
		cmake_minimum_required(VERSION 3.24 FATAL_ERROR)
		find_package(JPEG CONFIG GLOBAL QUIET)
	endif()

	if (NOT TARGET JPEG::JPEG)
		find_package(PkgConfig)
		if (PKG_CONFIG_FOUND)
			pkg_check_modules(libjpeg_PKG IMPORTED_TARGET GLOBAL libjpeg)

			if (TARGET PkgConfig::libjpeg_PKG)
				add_library(JPEG::JPEG ALIAS PkgConfig::libjpeg_PKG)
			endif()
		endif()
	endif()

	if (TARGET JPEG::JPEG)
		message(STATUS "found JPEG::JPEG")
	endif()
endif()

if (NOT TARGET JPEG::JPEG)
	if (TOMATO_DEP_LIBJPEG_USE_SYSTEM)
		message(WARNING "falling back to own JPEG::JPEG")
	endif()

	FetchContent_Declare(libjpeg
		GIT_REPOSITORY https://github.com/libjpeg-turbo/libjpeg-turbo
		GIT_TAG 3.2.2 # latest 28-12-2026
		GIT_SHALLOW TRUE
		SOURCE_SUBDIR "__dont_submodule__"
	)
	FetchContent_MakeAvailable(libjpeg)

	set(libjpeg_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/libjpeg-build")
	set(libjpeg_INSTALL_DIR "${CMAKE_CURRENT_BINARY_DIR}/libjpeg-install")

	add_custom_target(libjpeg_external
		COMMAND "${CMAKE_COMMAND}"
			-S "${libjpeg_SOURCE_DIR}"
			-B "${libjpeg_BUILD_DIR}"
			"-DCMAKE_INSTALL_PREFIX=${libjpeg_INSTALL_DIR}"
			-DCMAKE_INSTALL_LIBDIR=lib
			-DENABLE_SHARED=OFF
			-DENABLE_STATIC=ON
			-DWITH_TOOLS=OFF
			-DWITH_TESTS=OFF
			-DWITH_TURBOJPEG=OFF

		COMMAND "${CMAKE_COMMAND}"
			--build "${libjpeg_BUILD_DIR}"
			--target install

		BYPRODUCTS "${libjpeg_INSTALL_DIR}/lib/libjpeg.a"
		COMMENT "Building libjpeg-turbo externally"
		VERBATIM
	)

	file(MAKE_DIRECTORY "${libjpeg_INSTALL_DIR}/include")

	add_library(JPEG::JPEG STATIC IMPORTED GLOBAL)
	set_target_properties(JPEG::JPEG PROPERTIES
		IMPORTED_LOCATION "${libjpeg_INSTALL_DIR}/lib/libjpeg.a"
		INTERFACE_INCLUDE_DIRECTORIES "${libjpeg_INSTALL_DIR}/include"
	)

	add_dependencies(JPEG::JPEG libjpeg_external)
endif()

