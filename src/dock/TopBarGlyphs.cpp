/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "TopBarGlyphs.h"

#include <FindDirectory.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <Path.h>
#include <Roster.h>
#include <SupportDefs.h>
#include <View.h>

#include "NocturneWeather.h"

using namespace Nocturne;


// Draws the glyph for Wi-Fi (arcs, lit by signal), cable (a plug) or no
// connection (dimmed, with a slash). `at` is the left edge of a 22 pixel box.
void
DrawNetworkGlyph(BView* view, BPoint at, const NetworkStatus& status, rgb_color lit, rgb_color dim)
{
	float centerX = at.x + 11;
	view->SetPenSize(1.4);
	if (status.wireless || !status.known) {
		float baseY = at.y + 15;
		for (int32 bar = 1; bar <= 3; bar++) {
			view->SetHighColor(status.connected && bar <= status.signal ? lit : dim);
			float radius = bar * 4;
			view->StrokeArc(BPoint(centerX, baseY), radius, radius, 45, 90);
		}
		view->SetHighColor(status.connected ? lit : dim);
		view->FillEllipse(BPoint(centerX, baseY - 0.5), 1.4, 1.4);
	} else {
		view->SetHighColor(status.connected ? lit : dim);
		view->StrokeRoundRect(BRect(centerX - 7, at.y + 2, centerX + 7, at.y + 11), 2, 2);
		for (int32 pin = -1; pin <= 1; pin++) {
			view->StrokeLine(
				BPoint(centerX + pin * 4, at.y + 6), BPoint(centerX + pin * 4, at.y + 11));
		}
		view->StrokeLine(BPoint(centerX, at.y + 11), BPoint(centerX, at.y + 15));
	}
	if (!status.connected) {
		view->SetHighColor(lit);
		view->StrokeLine(BPoint(centerX - 9, at.y + 15), BPoint(centerX + 9, at.y));
	}
	view->SetPenSize(1);
}


// A battery outline with four segments, lit to the charge: green, then the accent. Low charge is
// drawn in the failure color.
void
DrawBatteryGlyph(BView* view, BPoint at, const BatteryStatus& status, rgb_color lit, rgb_color dim)
{
	BRect body(at.x, at.y + 3, at.x + 21, at.y + 13);
	view->SetPenSize(1);
	view->SetHighColor(dim);
	view->StrokeRoundRect(body, 2, 2);
	view->FillRect(BRect(body.right + 1, at.y + 6, body.right + 2, at.y + 10));

	bool low = status.percent <= 15 && !status.charging;
	int32 segments = (status.percent + 24) / 25;
	rgb_color empty = dim;
	empty.alpha = 60;
	for (int32 i = 0; i < 4; i++) {
		BRect segment(body.left + 2 + i * 4.75f, body.top + 2, body.left + 5 + i * 4.75f,
			body.bottom - 2);
		if (i >= segments)
			view->SetHighColor(empty);
		else if (low)
			view->SetHighColor(ui_color(B_FAILURE_COLOR));
		else
			view->SetHighColor(i < 2 ? ui_color(B_SUCCESS_COLOR) : lit);
		view->FillRect(segment);
	}
	if (status.charging) {
		// a small bolt over the bar
		view->SetHighColor(ui_color(B_MENU_BACKGROUND_COLOR));
		view->StrokeLine(BPoint(body.left + 12, body.top + 1), BPoint(body.left + 8, body.top + 5));
		view->StrokeLine(BPoint(body.left + 8, body.top + 5), BPoint(body.left + 13, body.top + 5));
		view->StrokeLine(
			BPoint(body.left + 13, body.top + 5), BPoint(body.left + 9, body.bottom - 1));
	}
}


// A camera: a body with a lens and a small bump on top.
void
DrawCameraGlyph(BView* view, BPoint at, rgb_color lit)
{
	view->SetHighColor(lit);
	view->SetPenSize(1.4);
	view->StrokeRoundRect(BRect(at.x + 1, at.y + 4, at.x + 17, at.y + 15), 2, 2);
	view->SetPenSize(1);
	view->FillRect(BRect(at.x + 5, at.y + 2, at.x + 9, at.y + 4));
	view->SetPenSize(1.4);
	view->StrokeEllipse(BPoint(at.x + 9, at.y + 9.5f), 3.2f, 3.2f);
	view->SetPenSize(1);
}


// A keyboard: a rounded body with three rows of keys and a space bar.
void
DrawKeyboardGlyph(BView* view, BPoint at, rgb_color lit)
{
	view->SetHighColor(lit);
	view->SetPenSize(1.4);
	view->StrokeRoundRect(BRect(at.x, at.y + 3, at.x + 21, at.y + 14), 3, 3);
	view->SetPenSize(1);
	for (int32 row = 0; row < 2; row++) {
		for (int32 key = 0; key < 5; key++) {
			float left = at.x + 3.5f + key * 3.4f;
			float top = at.y + 5.5f + row * 2.8f;
			view->FillRect(BRect(left, top, left + 1.8f, top + 1.3f));
		}
	}
	view->FillRect(BRect(at.x + 6, at.y + 11, at.x + 15, at.y + 12));
}


// A printer, 18 by 16 pixels: a sheet going in, the body and a sheet coming out. It is lit once a
// printer is set up, with an accent dot while it prints and a dot in the failure color when a
// document has failed.
void
DrawPrinterGlyph(BView* view, BPoint at, const PrinterStatus& status, rgb_color lit,
	rgb_color dim, rgb_color accent)
{
	view->SetHighColor(status.count > 0 ? lit : dim);
	view->SetPenSize(1.4);
	view->StrokeLine(BPoint(at.x + 4, at.y + 5), BPoint(at.x + 4, at.y + 1));
	view->StrokeLine(BPoint(at.x + 4, at.y + 1), BPoint(at.x + 13, at.y + 1));
	view->StrokeLine(BPoint(at.x + 13, at.y + 1), BPoint(at.x + 13, at.y + 5));
	view->StrokeRoundRect(BRect(at.x + 1, at.y + 5, at.x + 16, at.y + 12), 2, 2);
	view->StrokeRect(BRect(at.x + 4, at.y + 9, at.x + 13, at.y + 15));
	view->SetPenSize(1);
	if (status.failed > 0 || status.waiting > 0) {
		view->SetHighColor(status.failed > 0 ? ui_color(B_FAILURE_COLOR) : accent);
		view->FillEllipse(BPoint(at.x + 17, at.y + 1), 2.5f, 2.5f);
	}
}


// Two thin bars, CPU and memory, filled from the bottom.
void
DrawLoadMeter(BView* view, BPoint at, const LoadMeter& meter, rgb_color lit, rgb_color dim)
{
	int32 values[2] = {meter.CpuPercent(), meter.MemoryPercent()};
	for (int32 i = 0; i < 2; i++) {
		BRect bar(at.x + i * 9, at.y + 1, at.x + i * 9 + 6, at.y + 15);
		view->SetHighColor(dim);
		view->StrokeRect(bar);
		float height = (bar.Height() - 2) * values[i] / 100.0f;
		if (height >= 1) {
			view->SetHighColor(values[i] > 90 ? ui_color(B_FAILURE_COLOR) : lit);
			view->FillRect(
				BRect(bar.left + 1, bar.bottom - 1 - height, bar.right - 1, bar.bottom - 1));
		}
	}
}


// A filled dot with an exclamation mark: there is something to update.
void
DrawUpdatesMark(BView* view, BPoint at, rgb_color accent)
{
	view->SetHighColor(accent);
	view->SetDrawingMode(B_OP_COPY);
	view->FillEllipse(BRect(at.x, at.y, at.x + 17, at.y + 17));
	view->SetHighColor(make_color(0x1a, 0x16, 0x06));
	view->FillRect(BRect(at.x + 8, at.y + 4, at.x + 9, at.y + 10));
	view->FillRect(BRect(at.x + 8, at.y + 12, at.x + 9, at.y + 13));
}


// A small picture of the weather, 18 by 18 pixels: sun or moon when it is clear, a cloud with
// rain, snow or a bolt otherwise.
void
DrawWeatherGlyph(BView* view, BPoint at, WeatherKind kind, bool day, rgb_color lit, rgb_color dim,
	rgb_color accent)
{
	view->SetPenSize(1);
	if (kind == kWeatherClear) {
		if (day) {
			view->SetHighColor(accent);
			view->FillEllipse(BRect(at.x + 5, at.y + 5, at.x + 12, at.y + 12));
			for (int32 i = 0; i < 8; i++) {
				float angle = i * 3.14159265f / 4;
				view->StrokeLine(
					BPoint(at.x + 8.5f + sinf(angle) * 6, at.y + 8.5f - cosf(angle) * 6),
					BPoint(at.x + 8.5f + sinf(angle) * 8.5f, at.y + 8.5f - cosf(angle) * 8.5f));
			}
		} else {
			// a crescent: a disc with a bar-colored disc taken out of it
			view->SetHighColor(lit);
			view->FillEllipse(BRect(at.x + 2, at.y + 2, at.x + 15, at.y + 15));
			view->SetHighColor(ui_color(B_MENU_BACKGROUND_COLOR));
			view->FillEllipse(BRect(at.x + 6, at.y, at.x + 18, at.y + 12));
		}
		return;
	}

	view->SetHighColor(kind == kWeatherFog ? dim : lit);
	view->FillEllipse(BRect(at.x, at.y + 5, at.x + 8, at.y + 13));
	view->FillEllipse(BRect(at.x + 4, at.y + 1, at.x + 13, at.y + 10));
	view->FillEllipse(BRect(at.x + 9, at.y + 5, at.x + 17, at.y + 13));
	view->FillRect(BRect(at.x + 4, at.y + 8, at.x + 13, at.y + 13));
	view->SetHighColor(accent);
	switch (kind) {
		case kWeatherRain:
			for (int32 i = 0; i < 3; i++) {
				view->StrokeLine(BPoint(at.x + 4 + i * 4, at.y + 15),
					BPoint(at.x + 3 + i * 4, at.y + 17));
			}
			break;
		case kWeatherSnow:
			for (int32 i = 0; i < 3; i++)
				view->FillRect(BRect(at.x + 3 + i * 4, at.y + 15, at.x + 4 + i * 4, at.y + 16));
			break;
		case kWeatherStorm:
			view->StrokeLine(BPoint(at.x + 10, at.y + 12), BPoint(at.x + 7, at.y + 15));
			view->StrokeLine(BPoint(at.x + 7, at.y + 15), BPoint(at.x + 10, at.y + 15));
			view->StrokeLine(BPoint(at.x + 10, at.y + 15), BPoint(at.x + 8, at.y + 18));
			break;
		case kWeatherFog:
			view->SetHighColor(dim);
			view->StrokeLine(BPoint(at.x + 2, at.y + 15), BPoint(at.x + 15, at.y + 15));
			view->StrokeLine(BPoint(at.x + 4, at.y + 17), BPoint(at.x + 13, at.y + 17));
			break;
		default:
			break;
	}
}


void
OpenPreferences(const char* name)
{
	BPath path;
	if (find_directory(B_SYSTEM_PREFERENCES_DIRECTORY, &path) != B_OK)
		return;
	path.Append(name);
	entry_ref ref;
	if (get_ref_for_path(path.Path(), &ref) == B_OK)
		be_roster->Launch(&ref);
}
