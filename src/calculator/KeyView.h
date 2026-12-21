/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef KEY_VIEW_H
#define KEY_VIEW_H


#include <String.h>
#include <View.h>

#include "CalculatorKeys.h"


class KeyView : public BView {
public:
	KeyView(const KeyDefinition& definition, int32 index);
	void SetLabel(const char* label);
	void SetActive(bool active);
	virtual void Draw(BRect);
	virtual void MouseDown(BPoint);
	virtual void MouseUp(BPoint where);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*);

private:
	const KeyDefinition&	fDefinition;
	BString					fLabel;
	int32					fIndex;
	bool					fActive;
	bool					fHover;
	bool					fPressed;
};


#endif	// KEY_VIEW_H
