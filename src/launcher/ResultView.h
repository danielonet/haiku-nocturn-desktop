/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef RESULT_VIEW_H
#define RESULT_VIEW_H


#include <ObjectList.h>
#include <SupportDefs.h>
#include <View.h>

#include "LauncherDefs.h"


class LauncherWindow;

class ResultView : public BView {
public:
	ResultView(LauncherWindow* owner);
	virtual ~ResultView();
	virtual void Draw(BRect update);
	virtual void MouseDown(BPoint where);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*);
	void SetResults(const BObjectList<Result, true>& results, const char* queryText);
	void Move(int32 delta);
	void SelectNextGroup();
	void OpenSelected();
	void SetSearching(bool searching);

	void SetGroupFilter(int32 group);
	float PreferredHeight() const;
	void SetMaxHeight(float height);

	bool IsEmpty() const;
	bool IsSearching() const;

private:
	void Rebuild();
	BRect RowRect(int32 visibleIndex, int32* groupHeaderAbove) const;

	struct Row {
		bool header;
		int32 result;
		Group group;
	};

	LauncherWindow* fOwner;
	BObjectList<Result, true> fAll;
	BObjectList<Result, false> fShown;
	Row* fRows;
	int32 fRowCount;
	int32 fSelected; // index into fRows
	int32 fFilter; // -1 all
	BString fFooter;
	// what was typed: the words to mark in a page of the User Guide
	BString fQueryText;
	bool fSearching;
	float fMaxHeight; // 0 for no limit
};


#endif	// RESULT_VIEW_H
