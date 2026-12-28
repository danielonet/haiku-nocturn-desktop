/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PlayerAudio.h"

#include <math.h>
#include <stdio.h>


void
MeasureLevels(const float* samples, int64 frames, int32 channels, float& left, float& right)
{
	left = 0;
	right = 0;
	if (samples == NULL || frames <= 0 || channels <= 0)
		return;

	double leftSum = 0;
	double rightSum = 0;
	for (int64 i = 0; i < frames; i++) {
		float first = samples[i * channels];
		float second = channels > 1 ? samples[i * channels + 1] : first;
		leftSum += first * first;
		rightSum += second * second;
	}
	left = static_cast<float>(sqrt(leftSum / frames));
	right = static_cast<float>(sqrt(rightSum / frames));
}


BString
FormatAudioText(float frameRate, int32 channels)
{
	char rate[32];
	float kilohertz = frameRate / 1000;
	if (fabsf(kilohertz - roundf(kilohertz)) < 0.05f)
		snprintf(rate, sizeof(rate), "%.0f kHz", kilohertz);
	else
		snprintf(rate, sizeof(rate), "%.1f kHz", kilohertz);

	BString text(rate);
	text << "  -  ";
	if (channels == 1)
		text << "Mono";
	else if (channels == 2)
		text << "Stereo";
	else
		text << channels << " channels";
	return text;
}
