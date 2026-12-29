#include "./image_loader_jpeg.hpp"

#include <jpeglib.h>

#include <stdexcept>
#include <iostream>
#include <cassert>

static void error_exit(j_common_ptr cinfo) {
	char message[JMSG_LENGTH_MAX];
	cinfo->err->format_message(cinfo, message);
	throw std::runtime_error(message);
}

ImageLoaderJpeg::ImageInfo ImageLoaderJpeg::loadInfoFromMemory(const uint8_t* data, uint64_t data_size) {

	jpeg_decompress_struct jdctx{};
	jpeg_error_mgr jerr{};
	jdctx.err = jpeg_std_error(&jerr);
	jerr.error_exit = error_exit;

	try {
		jpeg_create_decompress(&jdctx);

		jpeg_mem_src(&jdctx, static_cast<const unsigned char *>(data), data_size);

		ImageInfo res;

		if (jpeg_read_header(&jdctx, true) != JPEG_HEADER_OK) {
			jpeg_destroy_decompress(&jdctx);
			return res;
		}

		res.width = jdctx.image_width;
		res.height = jdctx.image_height;
		res.file_ext = "jpg";

		jpeg_destroy_decompress(&jdctx);

		return res;
	} catch (const std::runtime_error& e) {
		std::cerr << "IL_JPEG error: " << e.what() << "\n";
		jpeg_destroy_decompress(&jdctx);
		return {};
	}
}

ImageLoaderJpeg::ImageResult ImageLoaderJpeg::loadFromMemoryRGBA(const uint8_t* data, uint64_t data_size) {
	jpeg_decompress_struct jdctx{};
	jpeg_error_mgr jerr{};
	jdctx.err = jpeg_std_error(&jerr);
	jerr.error_exit = error_exit;

	try {
		jpeg_create_decompress(&jdctx);

		jpeg_mem_src(&jdctx, static_cast<const unsigned char *>(data), data_size);

		ImageResult res;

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
			jpeg_destroy_decompress(&jdctx);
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
		new_frame.data.resize(4ul * jdctx.output_width * jdctx.output_height);

		while (jdctx.output_scanline < jdctx.output_height) {
			auto* current_out_line = new_frame.data.data() + jdctx.output_scanline * jdctx.output_width * 4ul;
#ifdef JCS_ALPHA_EXTENSIONS
			JSAMPLE* row_ptr = static_cast<JSAMPLE*>(current_out_line);
#else
			JSAMPLE* row_ptr = row.data();
#endif
			if (jpeg_read_scanlines(&jdctx, &row_ptr, 1) != 1) {
				std::cerr << "IL_JPEG error: jpeg_read_scanlines() failed!\n";
				jpeg_destroy_decompress(&jdctx);
				return {};
			}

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

		if (!jpeg_finish_decompress(&jdctx)) {
			std::cerr << "IL_JPEG error: jpeg decompression failed!\n";
			jpeg_destroy_decompress(&jdctx);
			return {};
		}

		res.width = jdctx.output_width;
		res.height = jdctx.output_height;
		res.file_ext = "jpg";

		jpeg_destroy_decompress(&jdctx);

		std::cout << "IL_JPEG: loaded img " << res.width << "x" << res.height << "\n";

		return res;
	} catch (const std::runtime_error& e) {
		std::cerr << "IL_JPEG error: " << e.what() << "\n";
		jpeg_destroy_decompress(&jdctx);
		return {};
	}
}


std::vector<uint8_t> ImageEncoderJpeg::encodeToMemoryRGBA(const ImageResult& input_image, const std::map<std::string, float>& extra_options) {
	if (input_image.frames.empty()) {
		std::cerr << "IE_JPEG error: empty image\n";
		return {};
	}

	if (input_image.frames.size() > 1) {
		std::cerr << "IE_JPEG warning: image with animation, only first frame will be encoded!\n";
	}

	const auto& frame = input_image.frames.front();
	const auto width = input_image.width;
	const auto height = input_image.height;

	if (width == 0 || height == 0 || frame.data.size() < 4ull * width * height) {
		std::cerr << "IE_JPEG errror: invalid frame data or size\n";
		return {};
	}

	// setup options
	float quality = 80.f;
	if (extra_options.count("quality")) {
		quality = extra_options.at("quality");
	}
	if (quality < 1.f) {
		quality = 1.f;
	} else if (quality > 100.f) {
		quality = 100.f;
	}

	jpeg_compress_struct jcctx{};
	jpeg_error_mgr jerr{};
	jcctx.err = jpeg_std_error(&jerr);
	jerr.error_exit = error_exit;

	unsigned char* output = nullptr;
	unsigned long output_size = 0;

	try {
		jpeg_create_compress(&jcctx);

		jcctx.image_width = static_cast<JDIMENSION>(width);
		jcctx.image_height = static_cast<JDIMENSION>(height);
#ifdef JCS_ALPHA_EXTENSIONS
		jcctx.input_components = 4;
		jcctx.in_color_space = JCS_EXT_RGBA;
#else
		jcctx.input_components = 3;
		jcctx.in_color_space = JCS_RGB;
#endif
		jpeg_set_defaults(&jcctx);
		jpeg_set_quality(&jcctx, (int)quality, false);

		jpeg_mem_dest(&jcctx, &output, &output_size);

		jpeg_start_compress(&jcctx, true);

#ifndef JCS_ALPHA_EXTENSIONS
		std::vector<JSAMPLE> row(width * 3);
#endif

		while (jcctx.next_scanline < jcctx.image_height) {
			const uint8_t* src = frame.data.data() + static_cast<uint64_t>(jcctx.next_scanline) * width * 4;

#ifdef JCS_ALPHA_EXTENSIONS
			JSAMPLE* row_ptr = const_cast<JSAMPLE*>(src);
#else
			// rgba to rgb
			for (std::size_t x = 0; x < width; x++) {
				row[x * 3 + 0] = src[x * 4 + 0];
				row[x * 3 + 1] = src[x * 4 + 1];
				row[x * 3 + 2] = src[x * 4 + 2];
			}

			JSAMPLE* row_ptr = row.data();
#endif
			if (jpeg_write_scanlines(&jcctx, &row_ptr, 1) != 1) {
				std::cerr << "IE_JPEG errror: jpeg_write_scanlines() failed!\n";
				jpeg_destroy_compress(&jcctx);
				free(output);
				return {};
			}
		}

		jpeg_finish_compress(&jcctx);

		std::vector<uint8_t> result(output, output + output_size);
		jpeg_destroy_compress(&jcctx);
		free(output);

		std::cerr << "IE_JPEG: compressed " << width << "x" << height << " to jpeg of size " << output_size << "\n";

		return result;
	} catch (const std::runtime_error& e) {
		std::cerr << "IL_JPEG error: " << e.what() << "\n";
		jpeg_destroy_compress(&jcctx);
		free(output);
		return {};
	}
}
