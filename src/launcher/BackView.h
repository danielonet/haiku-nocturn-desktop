/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef BACK_VIEW_H
#define BACK_VIEW_H


#include <View.h>


class LauncherWindow;

class BackView : public BView {
public:
	BackView(BRect frame, LauncherWindow* owner);
	virtual void Draw(BRect);

private:
	LauncherWindow* fOwner;
};


#endif	// BACK_VIEW_H
