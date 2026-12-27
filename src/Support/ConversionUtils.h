// ConversionUtils.h

#ifndef __ConversionUtils_H__
#define __ConversionUtils_H__

// Support Kit
#include <ByteOrder.h>
#include <SupportDefs.h>

#include <Debug.h>
#define D_CONVERT(x) //PRINT (x)

// -------------------------------------------------------- //
// Converting to float
// -------------------------------------------------------- //

void uint8_to_float(uint8 *from, float **to,
					uint32 channelCount, uint32 numFrames);
void int16_to_float(int16 *from, float **to,
					uint32 channelCount, uint32 numFrames,
					uint32 byteOrder);
void int32_to_float(int32 *from, float **to,
					uint32 channelCount, uint32 numFrames,
					uint32 byteOrder);

// -------------------------------------------------------- //
// Converting from float
// -------------------------------------------------------- //

void float_to_uint8(float **from, uint8 *to,
					uint32 channelCount, uint32 numFrames);
void float_to_int16(float **from, int16 *to,
					uint32 channelCount, uint32 numFrames,
					uint32 byteOrder);
void float_to_int32(float **from, int32 *to,
					uint32 channelCount, uint32 numFrames,
					uint32 byteOrder);

// -------------------------------------------------------- //
// (De)Interleaving
// -------------------------------------------------------- //

void split_channels(float *from, float **to, uint32 channelCount,
					uint32 numFrames, uint32 byteOrder);
void join_channels(float **from, float *to, int32 channels,
				   size_t size);

// -------------------------------------------------------- //
// Inline Definitions
// -------------------------------------------------------- //

// convert uint8 to float
inline void uint8_to_float(
	uint8 *from,
	float **to,
	uint32 channelCount,
	uint32 numFrames) {
	D_CONVERT(("uint8_to_float(%ld channels, %ld frames)\n",
			   channelCount, numFrames));

	for (uint32 frame = 0; frame < numFrames; frame++) {
		for (uint32 channel = 0; channel < channelCount; channel++) {
			to[channel][frame] = (float)(*from++ - 128) / 127.0f;
		}
	}
}

// convert int16 to float
inline void int16_to_float(
	int16 *from,
	float **to,
	uint32 channelCount,
	uint32 numFrames,
	uint32 byteOrder) {
	D_CONVERT(("int16_to_float(%ld channels, %ld frames)\n",
			   channelCount, numFrames));

	for (uint32 frame = 0; frame < numFrames; frame++) {
		for (uint32 channel = 0; channel < channelCount; channel++) {
			int16 sample;
			if (byteOrder == B_MEDIA_BIG_ENDIAN) {
				sample = B_BENDIAN_TO_HOST_INT16(*from++);
			}
			else {
				sample = B_LENDIAN_TO_HOST_INT16(*from++);
			}
			to[channel][frame] = (float)sample / 32767.0f;
		}
	}
}

// convert int32 to float
inline void int32_to_float(
	int32 *from,
	float **to,
	uint32 channelCount,
	uint32 numFrames,
	uint32 byteOrder) {
	D_CONVERT(("int32_to_float(%ld channels, %ld frames)\n",
			   channelCount, numFrames));

	for (uint32 frame = 0; frame < numFrames; frame++) {
		for (uint32 channel = 0; channel < channelCount; channel++) {
			int32 sample;
			if (byteOrder == B_MEDIA_BIG_ENDIAN) {
				sample = B_BENDIAN_TO_HOST_INT32(*from++);
			}
			else {
				sample = B_LENDIAN_TO_HOST_INT32(*from++);
			}
			to[channel][frame] = (float)sample / 2147483647.0f;
		}
	}
}

// convert float to uint8
inline void float_to_uint8(
	float **from,
	uint8 *to,
	uint32 channelCount,
	uint32 numFrames) {
	D_CONVERT(("float_to_uint8(%ld channels, %ld frames)\n",
			   channelCount, numFrames));

	for (uint32 frame = 0; frame < numFrames; frame++) {
		for (uint32 channel = 0; channel < channelCount; channel++) {
			*to++ = (uint8)(from[channel][frame] * 127.0f) + 128;
		}
	}
}

// convert float to int16
inline void float_to_int16(
	float **from,
	int16 *to,
	uint32 channelCount,
	uint32 numFrames,
	uint32 byteOrder) {
	D_CONVERT(("float_to_int16(%ld channels, %ld frames)\n",
			   channelCount, numFrames));

	for (uint32 frame = 0; frame < numFrames; frame++) {
		for (uint32 channel = 0; channel < channelCount; channel++) {
			int16 sample = (int16)(from[channel][frame] * 32767.0f);
			if (byteOrder == B_MEDIA_BIG_ENDIAN) {
				*to++ = B_HOST_TO_BENDIAN_INT16(sample);
			}
			else {
				*to++ = B_HOST_TO_LENDIAN_INT16(sample);
			}
		}
	}
}

// convert float to int32
inline void float_to_int32(
	float **from,
	int32 *to,
	uint32 channelCount,
	uint32 numFrames,
	uint32 byteOrder) {
	D_CONVERT(("float_to_int32(%ld channels, %ld frames)\n",
			   channelCount, numFrames));

	for (uint32 frame = 0; frame < numFrames; frame++) {
		for (uint32 channel = 0; channel < channelCount; channel++) {
			int16 sample = (int32)(from[channel][frame] * 2147483647.0f);
			if (byteOrder == B_MEDIA_BIG_ENDIAN) {
				*to++ = B_HOST_TO_BENDIAN_INT32(sample);
			}
			else {
				*to++ = B_HOST_TO_LENDIAN_INT32(sample);
			}
		}
	}
}

// convert interleaved float to multi-mono float
inline void split_channels(
	float *from,
	float **to,
	uint32 channelCount,
	uint32 numFrames,
	uint32 byteOrder) {
	D_CONVERT(("split_channels(%ld channels, %ld frames)\n",
			   channelCount, numFrames));

	for (uint32 frame = 0; frame < numFrames; frame++) {
		for (uint32 channel = 0; channel < channelCount; channel++) {
			if (byteOrder == B_MEDIA_BIG_ENDIAN) {
				to[channel][frame] = B_BENDIAN_TO_HOST_FLOAT(*from++);
			}
			else {
				to[channel][frame] = B_LENDIAN_TO_HOST_FLOAT(*from++);
			}
		}
	}
}

// convert multi-mono float to interleaved float
inline void join_channels(
	float **from,
	float *to,
	uint32 channelCount,
	uint32 numFrames,
	uint32 byteOrder) {
	D_CONVERT(("join_channels(%ld channels, %ld frames)\n",
			   channelCount, numFrames));

	for (uint32 frame = 0; frame < numFrames; frame++) {
		for (uint32 channel = 0; channel < channelCount; channel++) {
			if (byteOrder == B_MEDIA_BIG_ENDIAN) {
				*to++ = B_HOST_TO_BENDIAN_FLOAT(from[channel][frame]);
			}
			else {
				*to++ = B_HOST_TO_LENDIAN_FLOAT(from[channel][frame]);
			}
		}
	}
}

#endif /* __ConversionUtils__H__ */
