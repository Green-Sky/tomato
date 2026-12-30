#include "./image_loader_png.hpp"

#include <png.h>

#include <stdexcept>
#include <iostream>
#include <cassert>

//static void error_exit(j_common_ptr cinfo) {
//	char message[JMSG_LENGTH_MAX];
//	cinfo->err->format_message(cinfo, message);
//	throw std::runtime_error(message);
//}

ImageLoaderPNG::ImageInfo ImageLoaderPNG::loadInfoFromMemory(const uint8_t* data, uint64_t data_size) {
	png_image image{};
	image.version = PNG_IMAGE_VERSION;

	if (!png_image_begin_read_from_memory(&image, data, data_size)) {
		std::cerr << "IL_PNG error: " << image.message << "\n";
		png_image_free(&image);
		return {};
	}

	ImageInfo res;
	res.width = image.width;
	res.height = image.height;
	res.file_ext = "png";

	png_image_free(&image);

	return res;
}

ImageLoaderPNG::ImageResult ImageLoaderPNG::loadFromMemoryRGBA(const uint8_t* data, uint64_t data_size) {
	png_image image{};
	image.version = PNG_IMAGE_VERSION;

	if (!png_image_begin_read_from_memory(&image, data, data_size)) {
		std::cerr << "IL_PNG error: " << image.message << "\n";
		png_image_free(&image);
		return {};
	}

	if (image.width == 0 || image.height == 0) {
		png_image_free(&image);
		return {};
	}

	if (image.width > 16*1024 || image.height > 10*1024) {
		// TODO: scale down instead?
		std::cerr << "IL_PNG error: image too large\n";
		png_image_free(&image);
		return {};
	}

	image.format = PNG_FORMAT_RGBA;

	ImageResult res;
	auto& new_frame = res.frames.emplace_back();
	new_frame.ms = 0;
	new_frame.data.resize(PNG_IMAGE_SIZE(image));

	if (!png_image_finish_read(&image, NULL, new_frame.data.data(), 0, NULL)) {
		std::cerr << "IL_PNG error: " << image.message << "\n";
		png_image_free(&image);
		return {};
	}

	res.width = image.width;
	res.height = image.height;
	png_image_free(&image);

	return res;
}

