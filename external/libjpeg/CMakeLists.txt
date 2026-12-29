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
	set(libjpeg_INSTALL_LIBDIR "lib")
	set(libjpeg_LIBRARY
		"${libjpeg_INSTALL_DIR}/${libjpeg_INSTALL_LIBDIR}/${CMAKE_STATIC_LIBRARY_PREFIX}jpeg${CMAKE_STATIC_LIBRARY_SUFFIX}"
	)

	set(libjpeg_EXTERNAL_ARGS
		"-DCMAKE_INSTALL_PREFIX=${libjpeg_INSTALL_DIR}"
		"-DCMAKE_INSTALL_LIBDIR=${libjpeg_INSTALL_LIBDIR}"
		-DENABLE_SHARED=OFF
		-DENABLE_STATIC=ON
		-DWITH_TOOLS=OFF
		-DWITH_TESTS=OFF
		-DWITH_TURBOJPEG=OFF #hmmm
	)

	# forward toolchain
	if (CMAKE_TOOLCHAIN_FILE)
		get_filename_component(libjpeg_TOOLCHAIN_FILE "${CMAKE_TOOLCHAIN_FILE}" ABSOLUTE)
		list(APPEND libjpeg_EXTERNAL_ARGS "-DCMAKE_TOOLCHAIN_FILE=${libjpeg_TOOLCHAIN_FILE}")
	endif()

	# forward other env stuff
	foreach (var IN ITEMS
		VCPKG_TARGET_TRIPLET
		VCPKG_CHAINLOAD_TOOLCHAIN_FILE
		ANDROID
		ANDROID_PLATFORM
		ANDROID_ABI
		CMAKE_BUILD_TYPE
		CMAKE_MSVC_RUNTIME_LIBRARY)
		if (DEFINED ${var})
			list(APPEND libjpeg_EXTERNAL_ARGS "-D${var}=${${var}}")
		endif()
	endforeach()

	add_custom_target(libjpeg_external
		COMMAND "${CMAKE_COMMAND}"
			-S "${libjpeg_SOURCE_DIR}"
			-B "${libjpeg_BUILD_DIR}"
			${libjpeg_EXTERNAL_ARGS}

		COMMAND "${CMAKE_COMMAND}"
			--build "${libjpeg_BUILD_DIR}"
			--config "${CMAKE_BUILD_TYPE}"
			--target install

		BYPRODUCTS "${libjpeg_LIBRARY}"
		VERBATIM
	)

	file(MAKE_DIRECTORY "${libjpeg_INSTALL_DIR}/include")

	add_library(JPEG::JPEG STATIC IMPORTED GLOBAL)
	set_target_properties(JPEG::JPEG PROPERTIES
		IMPORTED_LOCATION "${libjpeg_LIBRARY}"
		INTERFACE_INCLUDE_DIRECTORIES "${libjpeg_INSTALL_DIR}/include"
	)

	add_dependencies(JPEG::JPEG libjpeg_external)
endif()

