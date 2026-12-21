/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "VuMeterView.h"

#include <algorithm>

#include <GradientLinear.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <Region.h>
#include <SupportDefs.h>
#include <View.h>

#include "NocturneDrawing.h"
#include "PlayerDefs.h"
#include "PlayerLibrary.h"


using namespace Nocturne;


VuMeterView::VuMeterView(const char* name, const char* channel)
	:
	BView(name, B_WILL_DRAW | B_SUBPIXEL_PRECISE),
	fChannel(channel),
	fNeedle(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
VuMeterView::MinSize()
{
	return BSize(80, 70);
}


BSize
VuMeterView::MaxSize()
{
	return BSize(B_SIZE_UNLIMITED, 70);
}


void
VuMeterView::Follow(float level)
{
	float target = MeterTarget(level);
	float rate = target > fNeedle ? 0.45f : 0.09f;
	float next = fNeedle + (target - fNeedle) * rate;
	if (fabsf(next - fNeedle) < 0.0015f && target == 0)
		next = 0;
	if (fabsf(next - fNeedle) > 0.001f) {
		fNeedle = next;
		Invalidate();
	}
}


void
VuMeterView::Draw(BRect)
{
	BRect bounds = Bounds();
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	SetHighColor(panel);
	FillRect(bounds);

	// the face: cream, a little darker toward the bottom, with a thin dark edge
	rgb_color cream = make_color(0xee, 0xe0, 0xb3);
	BRect face = bounds.InsetBySelf(0.5f, 0.5f);
	BGradientLinear gradient(face.LeftTop(), face.LeftBottom());
	gradient.AddColor(MixColor(cream, make_color(0xff, 0xff, 0xf0), 55), 0);
	gradient.AddColor(MixColor(cream, make_color(0x93, 0x60, 0x0f), 18), 255);
	SetDrawingMode(B_OP_ALPHA);
	FillRoundRect(face, 6, 6, gradient);
	SetHighColor(make_color(0x14, 0x16, 0x1b, 200));
	SetPenSize(1);
	StrokeRoundRect(face, 6, 6);

	// the pivot lies below the face, so the scale is the top of a wide arc
	float width = face.Width();
	BPoint pivot((face.left + face.right) / 2, face.bottom + face.Height() * 0.12f);
	float radius = std::min((width - 16) / (2 * sinf(kSweep)), pivot.y - face.top - 14);
	rgb_color ink = make_color(0x2a, 0x20, 0x10);
	rgb_color red = make_color(0xb8, 0x33, 0x25);
	float redStart = (0 - kMeterLowest) / (kMeterHighest - kMeterLowest);

	// the arc of the scale, the part over 0 VU in red, and its ticks
	for (int32 i = 0; i < kArcSteps; i++) {
		float from = static_cast<float>(i) / kArcSteps;
		float to = static_cast<float>(i + 1) / kArcSteps;
		SetHighColor(from >= redStart - 0.001f ? red : ink);
		SetPenSize(from >= redStart - 0.001f ? 2.4f : 1.2f);
		StrokeLine(_Point(pivot, radius, from), _Point(pivot, radius, to));
	}
	for (int32 i = 0; i <= kTicks; i++) {
		float position = static_cast<float>(i) / kTicks;
		SetHighColor(position >= redStart - 0.001f ? red : ink);
		SetPenSize(1);
		float length = i % 2 == 0 ? 7 : 4;
		StrokeLine(_Point(pivot, radius, position), _Point(pivot, radius - length, position));
	}

	BFont small(be_bold_font);
	small.SetSize(9);
	SetFont(&small);
	SetHighColor(ink);
	SetPenSize(1);
	DrawString("VU", BPoint((face.left + face.right) / 2 - small.StringWidth("VU") / 2,
		face.bottom - 8));
	DrawString(fChannel, BPoint(face.left + 7, face.top + 13));
	SetFont(be_plain_font);

	// the needle, which comes up from under the lower edge of the face
	BRegion clip(face.InsetByCopy(1, 1));
	ConstrainClippingRegion(&clip);
	float position = std::max(0.0f, std::min(1.05f, fNeedle));
	SetHighColor(make_color(0x14, 0x10, 0x08));
	SetPenSize(1.6f);
	StrokeLine(_Point(pivot, 0, position), _Point(pivot, radius + 3, position));
	FillEllipse(BPoint(pivot.x, face.bottom), 8, 6);
	ConstrainClippingRegion(NULL);
	SetDrawingMode(B_OP_COPY);
}


BPoint
VuMeterView::_Point(BPoint pivot, float radius, float position)
{
	float angle = (position * 2 - 1) * kSweep;
	return BPoint(pivot.x + sinf(angle) * radius, pivot.y - cosf(angle) * radius);
}
