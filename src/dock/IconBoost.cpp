/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "IconBoost.h"

#include <algorithm>


void
BoostPixels(uint8* bits, int32 length, float saturation, float brightness)
{
	if (bits == NULL)
		return;

	for (int32 i = 0; i + 3 < length; i += 4) {
		if (bits[i + 3] == 0)
			continue;
		float blue = bits[i];
		float green = bits[i + 1];
		float red = bits[i + 2];
		float luma = 0.299f * red + 0.587f * green + 0.114f * blue;
		blue = (luma + (blue - luma) * saturation) * brightness;
		green = (luma + (green - luma) * saturation) * brightness;
		red = (luma + (red - luma) * saturation) * brightness;
		bits[i] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, blue)));
		bits[i + 1] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, green)));
		bits[i + 2] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, red)));
	}
}
