/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef TRANSPORT_BUTTON_H
#define TRANSPORT_BUTTON_H


#include <SupportDefs.h>
#include <View.h>

#include "PlayerDefs.h"


class TransportButton : public BView {
public:
	TransportButton(ButtonKind kind, uint32 what);
	virtual BSize MinSize();
	virtual BSize MaxSize();
	void SetPlaying(bool playing);
	virtual void Draw(BRect);
	virtual void MouseDown(BPoint);
	virtual void MouseUp(BPoint where);

private:
	ButtonKind fKind;
	uint32 fWhat;
	bool fPlaying;
	bool fDown;
};


#endif	// TRANSPORT_BUTTON_H
