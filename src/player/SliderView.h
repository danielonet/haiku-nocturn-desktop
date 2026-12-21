/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SLIDER_VIEW_H
#define SLIDER_VIEW_H


#include <Message.h>
#include <SupportDefs.h>
#include <View.h>


class SliderView : public BView {
public:
	SliderView(const char* name, uint32 what, float width);
	virtual BSize MinSize();
	virtual BSize MaxSize();
	void SetFraction(float fraction);
	virtual void Draw(BRect);
	virtual void MouseDown(BPoint where);
	virtual void MouseMoved(BPoint where, uint32, const BMessage*);
	virtual void MouseUp(BPoint where);

private:
	void _Move(BPoint where, bool release);

	uint32 fWhat;
	float fWidth;
	float fFraction;
	bool fDragging;
};


#endif	// SLIDER_VIEW_H
