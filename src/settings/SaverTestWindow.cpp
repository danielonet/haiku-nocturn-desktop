/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SaverTestWindow.h"

#include <Application.h>
#include <Message.h>
#include <Path.h>
#include <Screen.h>
#include <ScreenSaver.h>
#include <View.h>
#include <Window.h>

#include "NocturnePaths.h"
#include "SaverTestView.h"

using namespace Nocturne;


SaverTestWindow::SaverTestWindow(BScreenSaver* saver, image_id image)
	:
	BWindow(BScreen().Frame(), "Nocturne screen saver", B_NO_BORDER_WINDOW_LOOK,
		B_MODAL_ALL_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_MOVABLE | B_NOT_ZOOMABLE),
	fSaver(saver),
	fImage(image)
{
	AddChild(new SaverTestView(Bounds(), saver));
	be_app->HideCursor();
}


SaverTestWindow::~SaverTestWindow()
{
	be_app->ShowCursor();
	// The view stops the saver when it detaches, so it has to go before the saver does.
	for (;;) {
		BView* child = ChildAt(0);
		if (child == NULL)
			break;
		RemoveChild(child);
		delete child;
	}
	delete fSaver;
	unload_add_on(fImage);
}


SaverTestWindow*
SaverTestWindow::Create()
{
	BPath path;
	if (!FindNocturneFile("add-ons/Screen Savers/Nocturne", path))
		return NULL;
	image_id image = load_add_on(path.Path());
	if (image < 0)
		return NULL;

	BScreenSaver* (*instantiate)(BMessage*, image_id);
	if (get_image_symbol(image, "instantiate_screen_saver", B_SYMBOL_TYPE_TEXT,
			(void**)&instantiate) != B_OK) {
		unload_add_on(image);
		return NULL;
	}
	return new SaverTestWindow(instantiate(NULL, image), image);
}
