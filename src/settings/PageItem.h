/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PAGE_ITEM_H
#define PAGE_ITEM_H


#include <Font.h>
#include <ListItem.h>
#include <SupportDefs.h>
#include <View.h>


class PageItem : public BStringItem {
public:
	PageItem(const char* name, int32 page);
	virtual void Update(BView* owner, const BFont* font);
	virtual void DrawItem(BView* owner, BRect frame, bool complete);

private:
	int32 fPage;
};


#endif	// PAGE_ITEM_H
