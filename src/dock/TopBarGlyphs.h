/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef TOP_BAR_GLYPHS_H
#define TOP_BAR_GLYPHS_H


#include <GraphicsDefs.h>
#include <View.h>

#include "NocturneWeather.h"

#include "BatterySampler.h"
#include "LoadMeter.h"
#include "NetworkStatus.h"
#include "PrinterEntry.h"
#include "NocturneWeather.h"


// Draws the glyph for Wi-Fi (arcs, lit by signal), cable (a plug) or no
// connection (dimmed, with a slash). `at` is the left edge of a 22 pixel box.
void DrawNetworkGlyph(BView* view, BPoint at, const NetworkStatus& status, rgb_color lit,
	rgb_color dim);

// A battery outline with four segments, lit to the charge: green, then the accent. Low charge is
// drawn in the failure color.
void DrawBatteryGlyph(BView* view, BPoint at, const BatteryStatus& status, rgb_color lit,
	rgb_color dim);

// A camera: a body with a lens and a small bump on top.
void DrawCameraGlyph(BView* view, BPoint at, rgb_color lit);

// A keyboard: a rounded body with three rows of keys and a space bar.
void DrawKeyboardGlyph(BView* view, BPoint at, rgb_color lit);

// A printer, 18 by 16 pixels: a sheet going in, the body and a sheet coming out. It is lit once a
// printer is set up, with an accent dot while it prints and a dot in the failure color when a
// document has failed.
void DrawPrinterGlyph(BView* view, BPoint at, const PrinterStatus& status, rgb_color lit,
	rgb_color dim, rgb_color accent);

// Two thin bars, CPU and memory, filled from the bottom.
void DrawLoadMeter(BView* view, BPoint at, const LoadMeter& meter, rgb_color lit, rgb_color dim);

// A filled dot with an exclamation mark: there is something to update.
void DrawUpdatesMark(BView* view, BPoint at, rgb_color accent);

// A small picture of the weather, 18 by 18 pixels: sun or moon when it is clear, a cloud with
// rain, snow or a bolt otherwise.
void DrawWeatherGlyph(BView* view, BPoint at, Nocturne::WeatherKind kind, bool day,
	rgb_color lit, rgb_color dim, rgb_color accent);

void OpenPreferences(const char* name);


#endif	// TOP_BAR_GLYPHS_H
