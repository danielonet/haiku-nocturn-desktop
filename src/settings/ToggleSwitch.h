/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef TOGGLE_SWITCH_H
#define TOGGLE_SWITCH_H


#include <CheckBox.h>
#include <Message.h>
#include <SupportDefs.h>


class ToggleSwitch : public BCheckBox {
public:
	ToggleSwitch(const char* label, BMessage* message);
	virtual void GetPreferredSize(float* _width, float* _height);
	virtual BSize MinSize();
	virtual BSize MaxSize();
	// BCheckBox invalidates only the square of a check box when it changes, which is a part of
	// the pill. The rest of the pill kept the old knob, so a change repaints the whole view.
	virtual void SetValue(int32 value);
	virtual void SetEnabled(bool enabled);
	virtual void MakeFocus(bool focus = true);
	virtual void MouseDown(BPoint where);
	virtual void MouseUp(BPoint where);
	virtual void Draw(BRect updateRect);
};


#endif	// TOGGLE_SWITCH_H
