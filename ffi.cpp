#include <cstdint>
#include "dds_defs.h"
#include "rdo_bc_encoder.h"
#include "utils.h"

typedef uint8_t  u8;
typedef uint32_t u32;
typedef uint32_t u16;
typedef uint64_t u64;

#define MAX_IMG_SIDE 16384

#ifdef _MSC_VER
#define DllExport __declspec(dllexport)
#else
#define DllExport
#endif

extern "C" {

typedef enum : u32 {
	EC_OK                    = 0,
	EC_IMG_TOO_BIG           = 1,
	EC_BAD_FORMAT            = 2,
	EC_ENCODER_INIT_FAILED   = 3,
	EC_ENCODER_ENCODE_FAILED = 4,
} ErrorCode;

// w/h known externally
typedef struct {
	void *blocks;
	u32 num_blocks;
	ErrorCode ec;
} EncodedImage;

// BC2 & BC6 not used
typedef enum : u32 { BC1 = 1, BC3 = 3, BC4, BC5, BC7 = 7 } EncodeFormat;

// Encode pixels to a format
// pixels is expected to be in 8-bit RGBA format *only* and >= imgw * imgh
// dest is expected to be able to hold the pixel data
// w/h is expected to be <= 16384 for resonite
#define DIE(e) do { ret = e; return ret; } while(0);
DllExport
ErrorCode encode_pixels(utils::color_quad_u8 *pixels, void *dest, const u32 imgw, const u32 imgh,
	const EncodeFormat format, u8 perceptual
) {
	ErrorCode ret;
	rdo_bc::rdo_bc_params params;

	if (imgw > MAX_IMG_SIDE || imgh > MAX_IMG_SIDE) {
		DIE(EC_IMG_TOO_BIG);
	}
	switch (format) {
		case BC1: params.m_dxgi_format = DXGI_FORMAT_BC1_UNORM; break;
		case BC3: params.m_dxgi_format = DXGI_FORMAT_BC3_UNORM; break;
		case BC4: params.m_dxgi_format = DXGI_FORMAT_BC4_UNORM; break;
		case BC5: params.m_dxgi_format = DXGI_FORMAT_BC5_UNORM; break;
		case BC7: params.m_dxgi_format = DXGI_FORMAT_BC7_UNORM; break;
		default:  DIE(EC_BAD_FORMAT);
	}

	// set misc params
	params.m_perceptual = (bool)perceptual;

	// make u8 image
	// TODO: allow the encoder to directly read from a pointer and length
	// as to avoid this copying of data
	utils::image_u8 img(imgw, imgh);
	for (u32 i = 0; i < imgw * imgh; i++) {
		img.set_index_color_unsafe(i, pixels[i]);
	}

	// make encoder
	rdo_bc::rdo_bc_encoder encoder;
	if (!encoder.init(img, params)) {
		DIE(EC_ENCODER_INIT_FAILED);
	}

	if (!encoder.encode()) {
		DIE(EC_ENCODER_ENCODE_FAILED);
	}

	// TODO: allow the encoder to directly write to a pointer (instead of its internal vector)
	// as to not have to copy this over to c# land
	memcpy(dest, encoder.get_blocks(), encoder.get_total_blocks_size_in_bytes());

	return EC_OK;
}

} // extern "C"
