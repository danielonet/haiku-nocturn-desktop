/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PROCESS_ITEM_H
#define PROCESS_ITEM_H


#include <ListItem.h>
#include <String.h>
#include <View.h>

#include "ProcessRow.h"


class ProcessItem : public BListItem {
public:
	ProcessItem(team_id team);
	ProcessRow& Row();
	// right edges of the numeric columns, counted from the right edge of the list
	static void ColumnEdges(float width, float edges[4]);
	virtual void DrawItem(BView* owner, BRect frame, bool);

private:
	void _Right(BView* owner, const BString& text, float edge, float baseline);

	ProcessRow fRow;
};


int CompareProcesses(const void* first, const void* second);


#endif	// PROCESS_ITEM_H
