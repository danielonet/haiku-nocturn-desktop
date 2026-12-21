/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FILE_SYSTEMS_VIEW_H
#define FILE_SYSTEMS_VIEW_H


#include <stdlib.h>
#include <vector>

#include <String.h>
#include <View.h>


class FileSystemsView : public BView {
public:
	FileSystemsView();
	void Refresh();
	virtual void MouseDown(BPoint where);
	virtual void Draw(BRect);

private:
	void _Right(const char* text, float edge, float baseline);

	static const int32 kHeaderHeight = 32;
	static const int32 kRowHeight = 30;

	struct Row {
		BString device;
		BString directory;
		BString name;
		BString type;
		double total;
		double free;
	};

	std::vector<Row> fRows;
	int32 fSelected;
};


#endif	// FILE_SYSTEMS_VIEW_H
