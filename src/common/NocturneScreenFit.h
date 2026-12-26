/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_SCREEN_FIT_H
#define NOCTURNE_SCREEN_FIT_H


#include <algorithm>

#include <Rect.h>
#include <Screen.h>
#include <SupportDefs.h>
#include <Window.h>


namespace Nocturne {

// The part of the screen a window can use: below the top bar and above the dock, and room for
// the title tab that the frame of a window does not include.
static const float kScreenTopReserve = 34;
static const float kScreenBottomReserve = 88;
static const float kScreenSideReserve = 8;
static const float kWindowTabReserve = 28;

inline BRect
UsableScreenFrame(BRect screen)
{
	BRect usable(screen.left + kScreenSideReserve, screen.top + kScreenTopReserve,
		screen.right - kScreenSideReserve, screen.bottom - kScreenBottomReserve);
	// the title tab sits above the frame
	usable.top += kWindowTabReserve;
	return usable;
}


inline BRect
FitWindowFrame(BRect frame, BRect usable)
{
	float width = std::min(frame.Width(), usable.Width());
	float height = std::min(frame.Height(), usable.Height());
	float left = std::max(usable.left, std::min(frame.left, usable.right - width));
	float top = std::max(usable.top, std::min(frame.top, usable.bottom - height));
	return BRect(left, top, left + width, top + height);
}


// Brings a window that was made for a large screen to a small one: its frame and its smallest
// size fit the screen. The size stays on a screen that is large enough.
inline void
FitWindowToScreen(BWindow* window)
{
	BRect usable = UsableScreenFrame(BScreen(window).Frame());

	// a layout cannot make the window smaller than its contents: the smallest size follows the
	// screen, so that the window can be, and the contents are cut instead of the window
	float minWidth, maxWidth, minHeight, maxHeight;
	window->GetSizeLimits(&minWidth, &maxWidth, &minHeight, &maxHeight);
	if (minWidth > usable.Width() + 1 || minHeight > usable.Height() + 1) {
		window->SetSizeLimits(std::min(minWidth, usable.Width() + 1), maxWidth,
			std::min(minHeight, usable.Height() + 1), maxHeight);
	}

	BRect frame = window->Frame();
	BRect fitted = FitWindowFrame(frame, usable);
	if (fitted == frame)
		return;
	window->ResizeTo(fitted.Width(), fitted.Height());
	window->MoveTo(fitted.left, fitted.top);
}

}	// namespace Nocturne


#endif	// NOCTURNE_SCREEN_FIT_H
