/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SIDEBAR_ITEM_H
#define SIDEBAR_ITEM_H


#include <Font.h>
#include <ListItem.h>
#include <String.h>
#include <View.h>

#include "History.h"


class SidebarItem : public BListItem {
public:
	SidebarItem(const char* title, rgb_color color, const History* history, float maximum);
	void SetValue(const BString& value);
	virtual void Update(BView* owner, const BFont* font);
	virtual void DrawItem(BView* owner, BRect frame, bool);

private:
	BString fTitle;
	BString fValue;
	rgb_color fColor;
	const History* fHistory;
	float fMaximum;
};


#endif	// SIDEBAR_ITEM_H
