#include "./image_loader_jpeg.hpp"

#include <jpeglib.h>

#include <iostream>
#include <cassert>

ImageLoaderJpeg::ImageInfo ImageLoaderJpeg::loadInfoFromMemory(const uint8_t* data, uint64_t data_size) {
	ImageInfo res;

	jpeg_decompress_struct jdctx;
	jpeg_error_mgr jerr;
	jdctx.err = jpeg_std_error(&jerr);
	jpeg_create_decompress(&jdctx);

	jpeg_mem_src(&jdctx, static_cast<const unsigned char *>(data), data_size);

	if (jpeg_read_header(&jdctx, true) != JPEG_HEADER_OK) {
		jpeg_destroy_decompress(&jdctx);
		return res;
	}

	res.width = jdctx.image_width;
	res.height = jdctx.image_height;
	res.file_ext = "jpeg";

	jpeg_destroy_decompress(&jdctx);

	return res;
}

ImageLoaderJpeg::ImageResult ImageLoaderJpeg::loadFromMemoryRGBA(const uint8_t* data, uint64_t data_size) {
	ImageResult res;

	jpeg_decompress_struct jdctx;
	jpeg_error_mgr jerr;
	jdctx.err = jpeg_std_error(&jerr);
	jpeg_create_decompress(&jdctx);

	jpeg_mem_src(&jdctx, static_cast<const unsigned char *>(data), data_size);

	if (jpeg_read_header(&jdctx, true) != JPEG_HEADER_OK) {
		jpeg_destroy_decompress(&jdctx);
		return res;
	}

	if (jdctx.image_width == 0 || jdctx.image_height == 0) {
		jpeg_destroy_decompress(&jdctx);
		return res;
	}

	if (jdctx.image_width > 16*1024 || jdctx.image_height > 10*1024) {
		// TODO: scale down instead?
		std::cerr << "IL_JPEG error: image too large\n";
		return res;
	}

#ifdef JCS_ALPHA_EXTENSIONS
	jdctx.out_color_space = JCS_EXT_RGBA;
#else
	jdctx.out_color_space = JCS_RGB;
#endif

	if (!jpeg_start_decompress(&jdctx)) {
		jpeg_destroy_decompress(&jdctx);
		return res;
	}

#ifdef JCS_ALPHA_EXTENSIONS
	if (jdctx.output_components != 4) {
		std::cerr << "IL_JPEG error: failed to use jpeg alpha extension when requested\n";
		jpeg_destroy_decompress(&jdctx);
		return res;
	}
#else
	if (jdctx.output_components != 3) {
		std::cerr << "IL_JPEG error: output not 3 components, despite requested\n";
		jpeg_destroy_decompress(&jdctx);
		return res;
	}

	const uint64_t row_size = static_cast<uint64_t>(jdctx.output_width) * jdctx.output_components;
	std::vector<JSAMPLE> row(row_size);
#endif


	auto& new_frame = res.frames.emplace_back();
	new_frame.ms = 0;
	new_frame.data.resize(4 * jdctx.output_width * jdctx.output_height);

	while (jdctx.output_scanline < jdctx.output_height) {
		auto* current_out_line = new_frame.data.data() + jdctx.output_scanline * jdctx.output_width * 4;
#ifdef JCS_ALPHA_EXTENSIONS
		JSAMPLE* row_ptr = static_cast<JSAMPLE*>(current_out_line);
#else
		JSAMPLE* row_ptr = row.data();
#endif
		jpeg_read_scanlines(&jdctx, &row_ptr, 1);

#ifndef JCS_ALPHA_EXTENSIONS
		// convert rgb to rgba
		for (size_t i = 0; i < jdctx.output_width * 3; i += 3) {
			current_out_line[(i/3)*4 + 0] = row[i + 0];
			current_out_line[(i/3)*4 + 1] = row[i + 1];
			current_out_line[(i/3)*4 + 2] = row[i + 2];
			current_out_line[(i/3)*4 + 3] = 255;
		}
#endif
	}

	res.width = jdctx.output_width;
	res.height = jdctx.output_height;
	res.file_ext = "jpeg";

	jpeg_destroy_decompress(&jdctx);

	std::cout << "IL_JPEG: loaded img " << res.width << "x" << res.height << "\n";

	return res;
}

