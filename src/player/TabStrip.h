/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef TAB_STRIP_H
#define TAB_STRIP_H


#include <SupportDefs.h>
#include <View.h>


class TabStrip : public BView {
public:
	TabStrip();
	virtual BSize MinSize();
	virtual BSize MaxSize();
	void SetCurrent(int32 tab);
	virtual void Draw(BRect);
	virtual void MouseDown(BPoint where);

private:
	int32 fCurrent;
};


#endif	// TAB_STRIP_H
