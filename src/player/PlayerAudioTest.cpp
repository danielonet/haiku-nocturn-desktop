/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the sound arithmetic of Nocturne Player (loudness of a buffer, the track text) without
// a sound card: `make test`, then ./PlayerAudioTest.


#include "PlayerAudio.h"

#include <math.h>

#include "NocturneTest.h"


static bool
Near(float actual, float expected)
{
	return fabsf(actual - expected) < 0.0001f;
}


static void
TestMeasureLevels()
{
	float left = 9;
	float right = 9;

	// silence
	float silence[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	MeasureLevels(silence, 4, 2, left, right);
	NOCTURNE_CHECK(left == 0 && right == 0);

	// a constant sound has its value as its level
	float constant[8] = {0.5f, 0.25f, 0.5f, 0.25f, 0.5f, 0.25f, 0.5f, 0.25f};
	MeasureLevels(constant, 4, 2, left, right);
	NOCTURNE_CHECK(Near(left, 0.5f));
	NOCTURNE_CHECK(Near(right, 0.25f));

	// a square wave of -1 and 1 is as loud as its size; the sign does not count
	float square[4] = {1, -1, 1, -1};
	MeasureLevels(square, 4, 1, left, right);
	NOCTURNE_CHECK(Near(left, 1.0f) && Near(right, 1.0f));

	// mono has the same level on both sides
	float mono[2] = {0.6f, 0.8f};
	MeasureLevels(mono, 2, 1, left, right);
	NOCTURNE_CHECK(Near(left, right));
	NOCTURNE_CHECK(Near(left, sqrtf((0.36f + 0.64f) / 2)));

	// a channel beyond the second is not measured
	float surround[6] = {0.5f, 0.5f, 1.0f, 0.5f, 0.5f, 1.0f};
	MeasureLevels(surround, 2, 3, left, right);
	NOCTURNE_CHECK(Near(left, 0.5f) && Near(right, 0.5f));

	// one frame
	float one[2] = {0.3f, 0.4f};
	MeasureLevels(one, 1, 2, left, right);
	NOCTURNE_CHECK(Near(left, 0.3f) && Near(right, 0.4f));
}


static void
TestMeasureLevelsEdges()
{
	float left = 9;
	float right = 9;
	float samples[2] = {0.5f, 0.5f};

	// nothing to measure: silent, and nothing is read
	MeasureLevels(samples, 0, 2, left, right);
	NOCTURNE_CHECK(left == 0 && right == 0);

	left = right = 9;
	MeasureLevels(samples, -3, 2, left, right);
	NOCTURNE_CHECK(left == 0 && right == 0);

	left = right = 9;
	MeasureLevels(samples, 1, 0, left, right);
	NOCTURNE_CHECK(left == 0 && right == 0);

	left = right = 9;
	MeasureLevels(NULL, 4, 2, left, right);
	NOCTURNE_CHECK(left == 0 && right == 0);
}


static void
TestFormatAudioText()
{
	NOCTURNE_CHECK_STRING(FormatAudioText(44100, 2).String(), "44.1 kHz  -  Stereo");
	NOCTURNE_CHECK_STRING(FormatAudioText(48000, 2).String(), "48 kHz  -  Stereo");
	NOCTURNE_CHECK_STRING(FormatAudioText(22500, 1).String(), "22.5 kHz  -  Mono");
	// 22.05 kHz is within 0.05 of 22, so it is shown as 22
	NOCTURNE_CHECK_STRING(FormatAudioText(22050, 1).String(), "22 kHz  -  Mono");
	NOCTURNE_CHECK_STRING(FormatAudioText(96000, 6).String(), "96 kHz  -  6 channels");
	NOCTURNE_CHECK_STRING(FormatAudioText(8000, 1).String(), "8 kHz  -  Mono");
	// within 0.05 kHz of a whole number counts as whole
	NOCTURNE_CHECK_STRING(FormatAudioText(47980, 2).String(), "48 kHz  -  Stereo");
	NOCTURNE_CHECK_STRING(FormatAudioText(47900, 2).String(), "47.9 kHz  -  Stereo");
	NOCTURNE_CHECK_STRING(FormatAudioText(48000, 0).String(), "48 kHz  -  0 channels");
}


int
main()
{
	TestMeasureLevels();
	TestMeasureLevelsEdges();
	TestFormatAudioText();
	return NocturneTestResult();
}
