/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PROCESS_HEADER_H
#define PROCESS_HEADER_H


#include <String.h>
#include <View.h>

#include "ProcessRow.h"


class ProcessHeader : public BView {
public:
	ProcessHeader();
	virtual void Draw(BRect);
	virtual void MouseDown(BPoint where);

private:
	const char* _Label(const char* name, int32 column);
	void _Right(const char* text, float edge, float baseline);

	BString fLabel;
};


#endif	// PROCESS_HEADER_H
