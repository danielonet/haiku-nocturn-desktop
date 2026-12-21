/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UNLOCK_DIALOG_H
#define UNLOCK_DIALOG_H


// The Nocturne look for the screen saver's unlock dialog. Haiku's screen blanker creates the
// dialog (PasswordWindow) in its own team, the same team that loads the saver, and the saver
// stops drawing while the dialog is up. So the saver watches for that window and dresses it: it
// moves the controls and gives the window a background made from the photo behind it.
//
// The screen blanker unloads the saver before it deletes the dialog. A view of a class of our
// own would then be deleted by code that is gone, so everything that is left in the window is a
// stock view, all drawing goes into the background, and the state of the "show the password"
// button and of Caps Lock is polled.

#include <Bitmap.h>
#include <Button.h>
#include <String.h>
#include <TextControl.h>
#include <Window.h>

#include "UnlockLayout.h"
#include "UnlockPainter.h"

class BLayout;


class UnlockDialog {
public:
	UnlockDialog(const char* keymap, const char* owner, bool poem);
	~UnlockDialog();

	// The dialog of the screen blanker, or NULL while there is none or the application is busy.
	static BWindow* Find();

	// The window must be locked for all of these. Arrange() moves the controls the first time it
	// sees a window, and is false for a dialog it does not know, which keeps its own look.
	bool Arrange(BWindow* window);
	void SetPhoto(BWindow* window, const BBitmap* photo);
	void Update(BWindow* window);
	void Reset();

private:
	bool _TakeControls(BWindow* window);
	static void _MoveChildren(BView* from, BView* to);
	void _ReplaceWindowLayout(BWindow* window);
	static void _EmptyLayout(BLayout* layout);
	void _ArrangeField();
	void _ArrangeButtons();
	void _SetControlColors();
	void _ShowPassword(bool show);
	void _ApplyBackdrop();

private:
	UnlockTexts fTexts;
	UnlockLayout fLayout;
	float fScale;
	BWindow* fWindow;
	BView* fRoot;
		// holds the controls and has the drawing as its background
	BTextControl* fPassword;
	BButton* fEye;
	BButton* fUnlock;
	BBitmap* fGlass;
	bool fCapsLock;
	bool fHadText;
};


#endif	// UNLOCK_DIALOG_H
