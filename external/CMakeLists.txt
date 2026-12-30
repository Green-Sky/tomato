cmake_minimum_required(VERSION 3.14...3.24 FATAL_ERROR)

add_subdirectory(./entt)

add_subdirectory(./json)

add_subdirectory(./solanaceae_util)
add_subdirectory(./solanaceae_object_store)
add_subdirectory(./solanaceae_contact)
add_subdirectory(./solanaceae_message3)
add_subdirectory(./solanaceae_message_serializer)

add_subdirectory(./solanaceae_plugin)

add_subdirectory(./toxcore)
add_subdirectory(./solanaceae_toxcore)
add_subdirectory(./solanaceae_tox)

add_subdirectory(./sdl)
add_subdirectory(./freetype)
add_subdirectory(./plutosvg)
add_subdirectory(./imgui)
add_subdirectory(./implot)

add_subdirectory(./stb)
add_subdirectory(./libwebp)
add_subdirectory(./qoi)
add_subdirectory(./libqoirdo)
add_subdirectory(./libjpeg)
add_subdirectory(./libpng)

if (TOMATO_BREAKPAD)
	add_subdirectory(./breakpad)
endif()

