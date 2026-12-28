/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the pixel arithmetic of the lit dock icon without a bitmap: `make test`, then
// ./IconBoostTest.


#include "IconBoost.h"

#include "NocturneTest.h"


static void
TestUnchanged()
{
	// saturation 1 and brightness 1 keep every color (up to the rounding down of a float)
	uint8 pixel[4] = {100, 150, 200, 255};
	BoostPixels(pixel, 4, 1.0f, 1.0f);
	NOCTURNE_CHECK(pixel[0] >= 99 && pixel[0] <= 100);
	NOCTURNE_CHECK(pixel[1] >= 149 && pixel[1] <= 150);
	NOCTURNE_CHECK(pixel[2] >= 199 && pixel[2] <= 200);
	NOCTURNE_CHECK(pixel[3] == 255);
}


static void
TestBrightness()
{
	// a grey has no color to move, so only the brightness changes it
	uint8 grey[4] = {100, 100, 100, 255};
	BoostPixels(grey, 4, 1.35f, 1.3f);
	NOCTURNE_CHECK(grey[0] >= 129 && grey[0] <= 130);
	NOCTURNE_CHECK(grey[0] == grey[1] && grey[1] == grey[2]);
	NOCTURNE_CHECK(grey[3] == 255);

	// black stays black
	uint8 black[4] = {0, 0, 0, 255};
	BoostPixels(black, 4, 1.35f, 1.3f);
	NOCTURNE_CHECK(black[0] == 0 && black[1] == 0 && black[2] == 0);
}


static void
TestSaturation()
{
	// a red pixel (bytes blue 0, green 0, red 200) gets redder: the grey it moves away from is
	// 0.299 * 200 = 59.8
	uint8 red[4] = {0, 0, 200, 255};
	BoostPixels(red, 4, 2.0f, 1.0f);
	NOCTURNE_CHECK(red[2] == 255);
	NOCTURNE_CHECK(red[0] == 0 && red[1] == 0);

	// saturation 0 turns a color into its grey
	uint8 color[4] = {0, 0, 200, 255};
	BoostPixels(color, 4, 0.0f, 1.0f);
	NOCTURNE_CHECK(color[0] == color[1] && color[1] == color[2]);
	NOCTURNE_CHECK(color[0] >= 59 && color[0] <= 60);
}


static void
TestLimits()
{
	// the values stay in 0 to 255
	uint8 bright[4] = {250, 250, 250, 255};
	BoostPixels(bright, 4, 1.0f, 2.0f);
	NOCTURNE_CHECK(bright[0] == 255 && bright[1] == 255 && bright[2] == 255);

	uint8 dark[4] = {50, 50, 200, 255};
	BoostPixels(dark, 4, 5.0f, 1.0f);
	NOCTURNE_CHECK(dark[0] == 0);
}


static void
TestAlpha()
{
	// a pixel with no opacity is not touched, whatever its color bytes are
	uint8 clear[4] = {10, 20, 30, 0};
	BoostPixels(clear, 4, 2.0f, 2.0f);
	NOCTURNE_CHECK(clear[0] == 10 && clear[1] == 20 && clear[2] == 30 && clear[3] == 0);

	// a half transparent pixel keeps its alpha
	uint8 half[4] = {100, 100, 100, 128};
	BoostPixels(half, 4, 1.0f, 1.5f);
	NOCTURNE_CHECK(half[3] == 128);
	NOCTURNE_CHECK(half[0] >= 149 && half[0] <= 150);
}


static void
TestBuffer()
{
	// two pixels: each is treated on its own
	uint8 two[8] = {100, 100, 100, 255, 10, 20, 30, 0};
	BoostPixels(two, 8, 1.0f, 1.5f);
	NOCTURNE_CHECK(two[0] >= 149 && two[0] <= 150);
	NOCTURNE_CHECK(two[4] == 10 && two[5] == 20 && two[6] == 30);

	// a length that is not a multiple of four leaves the last bytes alone
	uint8 odd[6] = {100, 100, 100, 255, 7, 8};
	BoostPixels(odd, 6, 1.0f, 1.5f);
	NOCTURNE_CHECK(odd[4] == 7 && odd[5] == 8);

	// nothing to do, and nothing is read
	uint8 none[4] = {100, 100, 100, 255};
	BoostPixels(none, 0, 1.0f, 1.5f);
	NOCTURNE_CHECK(none[0] == 100);
	BoostPixels(none, -4, 1.0f, 1.5f);
	NOCTURNE_CHECK(none[0] == 100);
	BoostPixels(NULL, 4, 1.0f, 1.5f);
}


int
main()
{
	TestUnchanged();
	TestBrightness();
	TestSaturation();
	TestLimits();
	TestAlpha();
	TestBuffer();
	return NocturneTestResult();
}
