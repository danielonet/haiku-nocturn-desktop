/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VU_METER_VIEW_H
#define VU_METER_VIEW_H


#include <View.h>


class VuMeterView : public BView {
public:
	VuMeterView(const char* name, const char* channel);
	virtual BSize MinSize();
	virtual BSize MaxSize();
	// The loudness of the last moment of sound as a linear value, 0 for silence.
	void Follow(float level);
	virtual void Draw(BRect);

private:
	// A point on the arc of the scale, from 0 (left end) to 1 (right end).
	static BPoint _Point(BPoint pivot, float radius, float position);

	const char* fChannel;
	float fNeedle;
};


#endif	// VU_METER_VIEW_H
