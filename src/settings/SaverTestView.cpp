/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SaverTestView.h"

#include <InterfaceDefs.h>
#include <ScreenSaver.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>


SaverTestView::SaverTestView(BRect frame, BScreenSaver* saver)
	:
	BView(frame, "saver test", B_FOLLOW_ALL, B_WILL_DRAW | B_PULSE_NEEDED),
	fSaver(saver),
	fFrame(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


void
SaverTestView::AttachedToWindow()
{
	MakeFocus(true);
	Window()->SetPulseRate(fSaver->TickSize());
	fSaver->StartSaver(this, false);
}


void
SaverTestView::DetachedFromWindow()
{
	fSaver->StopSaver();
}


void
SaverTestView::Pulse()
{
	fSaver->Draw(this, fFrame++);
}


void
SaverTestView::Draw(BRect)
{
	fSaver->Draw(this, fFrame++);
}


void
SaverTestView::KeyDown(const char*, int32)
{
	Window()->PostMessage(B_QUIT_REQUESTED);
}


void
SaverTestView::MouseDown(BPoint)
{
	Window()->PostMessage(B_QUIT_REQUESTED);
}
