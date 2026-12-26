/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UnlockDialog.h"

#include <math.h>
#include <string.h>

#include <algorithm>

#include <Application.h>
#include <InterfaceDefs.h>
#include <Layout.h>
#include <LayoutItem.h>
#include <Screen.h>
#include <TextView.h>
#include <View.h>


// What a default button adds on each side for its frame.
static const float kDefaultButtonFrame = 3;

// The edge of a button, which the face of the Unlock button stays inside.
static const float kUnlockFaceInset = 2;


UnlockDialog::UnlockDialog(const char* keymap, const char* owner, bool poem)
	:
	fScale(1),
	fWindow(NULL),
	fRoot(NULL),
	fPassword(NULL),
	fEye(NULL),
	fUnlock(NULL),
	fGlass(NULL),
	fCapsLock(false),
	fHadText(false)
{
	fTexts.title = "Unlock screen saver";
	fTexts.keymap = keymap;
	fTexts.owner = owner;
	fTexts.poem = poem;
}


UnlockDialog::~UnlockDialog()
{
	delete fGlass;
}


// Windows of other programs are not reachable from here, so a title match inside this team is
// enough. When the user unlocks, the application thread holds its own lock while it stops the
// saver, which waits for the thread that calls this, so the lock is only tried for a moment.
BWindow*
UnlockDialog::Find()
{
	if (be_app == NULL || be_app->LockWithTimeout(50000) != B_OK)
		return NULL;
	BWindow* found = NULL;
	for (int32 i = 0; i < be_app->CountWindows(); i++) {
		BWindow* window = be_app->WindowAt(i);
		if (window != NULL && strcmp(window->Title(), "Enter password") == 0)
			found = window;
	}
	be_app->Unlock();
	return found;
}


bool
UnlockDialog::Arrange(BWindow* window)
{
	if (window == fWindow)
		return true;
	if (!_TakeControls(window))
		return false;
	fWindow = window;

	BRect screen = BScreen(window).Frame();
	fScale = UnlockScale(be_plain_font->Size(), screen.Width() + 1, screen.Height() + 1);

	UnlockMetrics metrics;
	metrics.scale = fScale;
	metrics.tabTextWidth
		= UnlockFont(kUnlockTabSize * fScale, true).StringWidth(fTexts.title.String());
	metrics.keymapWidth
		= UnlockFont(kUnlockSmallSize * fScale).StringWidth(fTexts.keymap.String());
	metrics.buttonTextWidth
		= UnlockFont(kUnlockButtonSize * fScale, true).StringWidth(fTexts.button.String());
	fLayout = LayOutUnlockDialog(metrics);

	_ArrangeField();
	_ArrangeButtons();

	// The saver does not draw while the dialog is up, so nothing repaints what the window leaves
	// uncovered. The new frame contains the old one, and the window is moved before it is
	// resized so that at every step it covers the old frame or the new one.
	BRect frame = fLayout.window;
	window->MoveTo(screen.left + floorf((screen.Width() - frame.Width()) / 2),
		screen.top + floorf((screen.Height() - frame.Height()) / 2));
	window->ResizeTo(frame.Width(), frame.Height());
	return true;
}


void
UnlockDialog::SetPhoto(BWindow* window, const BBitmap* photo)
{
	delete fGlass;
	fGlass = MakeUnlockGlass(photo, window->Frame(), fLayout);
	fCapsLock = (modifiers() & B_CAPS_LOCK) != 0;
	_SetControlColors();
	_ApplyBackdrop();
	fRoot->Invalidate();
}


// Called about ten times a second while the dialog is shown.
void
UnlockDialog::Update(BWindow* window)
{
	if (fGlass == NULL || window != fWindow)
		return;

	bool capsLock = (modifiers() & B_CAPS_LOCK) != 0;
	if (capsLock != fCapsLock) {
		fCapsLock = capsLock;
		_ApplyBackdrop();
		fRoot->Invalidate(fLayout.capsLock);
	}

	// the screen blanker empties the field after a wrong password: the next try starts hidden
	bool hasText = fPassword->TextView()->TextLength() > 0;
	if (fHadText && !hasText)
		fEye->SetValue(B_CONTROL_OFF);
	fHadText = hasText;

	bool show = fEye->Value() == B_CONTROL_ON;
	if (show == fPassword->TextView()->IsTypingHidden())
		_ShowPassword(show);
}


// The dialog went away: the next time it starts with the password hidden.
void
UnlockDialog::Reset()
{
	if (fWindow == NULL)
		return;
	fEye->SetValue(B_CONTROL_OFF);
	_ShowPassword(false);
	fHadText = false;
}


// Takes the controls of the screen blanker out of its own arrangement. What it reads from them
// and who they notify stays as it is.
bool
UnlockDialog::_TakeControls(BWindow* window)
{
	BTextControl* password = dynamic_cast<BTextControl*>(window->FindView("password"));
	BButton* unlock = dynamic_cast<BButton*>(window->FindView("unlock"));
	if (password == NULL || unlock == NULL)
		return false;

	// Up to R1/beta5 the controls are in a box, in a view that fills the window. Later versions
	// put them into the window with a layout; a view without a parent is a child of the window.
	BView* box = password->Parent();
	if (box != NULL) {
		fRoot = box->Parent();
		if (fRoot == NULL)
			return false;
		_MoveChildren(box, fRoot);
		box->RemoveSelf();
		delete box;
	} else
		_ReplaceWindowLayout(window);

	// A dialog can have more: a title, a Caps Lock warning, the key map, a button that shows the
	// password. The screen blanker may still change them, so they are kept, out of sight.
	for (int32 i = 0; i < fRoot->CountChildren(); i++) {
		BView* child = fRoot->ChildAt(i);
		if (child != password && child != unlock)
			child->MoveTo(-10000, -10000);
	}

	fPassword = password;
	fUnlock = unlock;
	fEye = new BButton(BRect(0, 0, 10, 10), "nocturne show password", NULL, NULL, B_FOLLOW_NONE);
	fEye->SetBehavior(BButton::B_TOGGLE_BEHAVIOR);
	fRoot->AddChild(fEye);

	// the words are drawn into the background, because a view paints a solid rectangle behind
	// its text, which shows on glass
	fTexts.label = password->Label();
	fTexts.button = unlock->Label();
	password->SetLabel("");
	password->SetDivider(0);
	unlock->SetLabel("");
	return true;
}


void
UnlockDialog::_MoveChildren(BView* from, BView* to)
{
	while (from->CountChildren() > 0) {
		BView* child = from->ChildAt(0);
		child->RemoveSelf();
		to->AddChild(child);
	}
}


// Puts the views of the window into one plain view that fills it, and takes the layout and the
// border of the window away.
void
UnlockDialog::_ReplaceWindowLayout(BWindow* window)
{
	fRoot = new BView(window->Bounds(), "nocturne glass", B_FOLLOW_ALL, B_WILL_DRAW);
	while (window->CountChildren() > 0) {
		BView* child = window->ChildAt(0);
		child->RemoveSelf();
		fRoot->AddChild(child);
	}
	if (window->GetLayout() != NULL) {
		_EmptyLayout(window->GetLayout());
		window->SetLayout(NULL);
	}
	window->AddChild(fRoot);
	window->SetLook(B_NO_BORDER_WINDOW_LOOK);
}


// The views took their own items along. What is left are the groups and the space between them,
// and a layout must not be deleted while it has items.
void
UnlockDialog::_EmptyLayout(BLayout* layout)
{
	while (layout->CountItems() > 0) {
		BLayoutItem* item = layout->RemoveItem(layout->CountItems() - 1);
		BLayout* group = dynamic_cast<BLayout*>(item);
		if (group != NULL)
			_EmptyLayout(group);
		delete item;
	}
}


void
UnlockDialog::_ArrangeField()
{
	// larger than the label, and bold while hidden, because the dot of a hidden password
	// grows with both
	BFont font = UnlockFont(kUnlockFieldSize * fScale, true);
	fPassword->SetFont(&font);
	fPassword->MoveTo(fLayout.field.LeftTop());
	fPassword->ResizeTo(fLayout.field.Width(), fLayout.field.Height());

	// The text view inside the field was laid out for the old size, so it sits at the top of
	// the field. It fills the field now, with its line in the middle and room on the left.
	BTextView* textView = fPassword->TextView();
	textView->SetFontAndColor(&font, B_FONT_ALL);
	BRect inside = fPassword->Bounds().InsetByCopy(2, 2);
	textView->MoveTo(inside.LeftTop());
	textView->ResizeTo(inside.Width(), inside.Height());
	font_height metrics;
	font.GetHeight(&metrics);
	float lineHeight = ceilf(metrics.ascent + metrics.descent + metrics.leading);
	float side = roundf(10 * fScale);
	float top = std::max(0.0f, floorf((inside.Height() + 1 - lineHeight) / 2));
	textView->SetInsets(side, top, side, 0);
	textView->SetText("");

	// the insets alone left the line at the top of the field on Haiku, so the text rectangle,
	// which is where the line is drawn, gets the same top and sides
	BRect bounds = textView->Bounds();
	textView->SetTextRect(BRect(side, top, bounds.right - side, bounds.bottom));
	fPassword->MakeFocus(true);
}


void
UnlockDialog::_ArrangeButtons()
{
	fEye->MoveTo(fLayout.eye.LeftTop());
	fEye->ResizeTo(fLayout.eye.Width(), fLayout.eye.Height());
	rgb_color base = ui_color(B_CONTROL_BACKGROUND_COLOR);
	BBitmap* icon = MakeEyeIcon(fScale, base, ui_color(B_CONTROL_TEXT_COLOR));
	fEye->SetIconBitmap(icon, B_INACTIVE_ICON_BITMAP, 0);
	delete icon;
	icon = MakeEyeIcon(fScale, base, ui_color(B_CONTROL_MARK_COLOR));
	fEye->SetIconBitmap(icon, B_ACTIVE_ICON_BITMAP, 0);
	delete icon;

	// taking the button out of its window made the window forget it as the default button,
	// which is what answers the Return key
	fUnlock->MakeDefault(true);
	BRect frame = fLayout.unlock.InsetByCopy(-kDefaultButtonFrame, -kDefaultButtonFrame);
	fUnlock->MoveTo(frame.LeftTop());
	fUnlock->ResizeTo(frame.Width(), frame.Height());
	// the face covers the button inside its edge, the control look draws the rest
	int32 inset = static_cast<int32>(roundf(kUnlockFaceInset * fScale));
	int32 width = static_cast<int32>(fLayout.unlock.Width()) + 1 - 2 * inset;
	int32 height = static_cast<int32>(fLayout.unlock.Height()) + 1 - 2 * inset;
	rgb_color back = ui_color(B_CONTROL_BACKGROUND_COLOR);
	rgb_color amber = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color ink = ui_color(B_WINDOW_TEXT_COLOR);
	icon = MakeUnlockButtonFace(fTexts.button.String(), fScale, width, height, back, amber, ink,
		false);
	fUnlock->SetIconBitmap(icon, B_INACTIVE_ICON_BITMAP, 0);
	delete icon;
	icon = MakeUnlockButtonFace(fTexts.button.String(), fScale, width, height, back, amber, ink,
		true);
	fUnlock->SetIconBitmap(icon, B_ACTIVE_ICON_BITMAP, 0);
	delete icon;
}


// The controls draw their rounded edges over their view color, so they get the color of the
// glass behind them. The low color is what fills a button.
void
UnlockDialog::_SetControlColors()
{
	rgb_color glass = EdgeColor(fGlass, fPassword->Frame());
	fPassword->SetViewColor(glass);
	fPassword->SetLowColor(glass);
	fEye->SetViewColor(EdgeColor(fGlass, fEye->Frame()));
	fEye->SetLowColor(ui_color(B_CONTROL_BACKGROUND_COLOR));
	fUnlock->SetViewColor(EdgeColor(fGlass, fUnlock->Frame()));
	fUnlock->SetLowColor(ui_color(B_CONTROL_HIGHLIGHT_COLOR));
	fPassword->Invalidate();
	fEye->Invalidate();
	fUnlock->Invalidate();
}


void
UnlockDialog::_ShowPassword(bool show)
{
	// HideTyping() empties the field, so the text and the selection are put back
	BTextView* textView = fPassword->TextView();
	BString text(textView->Text());
	int32 start;
	int32 end;
	textView->GetSelection(&start, &end);
	BFont font = UnlockFont(kUnlockFieldSize * fScale, !show);
	textView->SetFontAndColor(&font, B_FONT_ALL);
	textView->HideTyping(!show);
	textView->SetText(text.String());
	textView->Select(start, end);
	// SetText() went back to the start of a long password: show the end, where the typing is
	textView->ScrollToSelection();
}


void
UnlockDialog::_ApplyBackdrop()
{
	BBitmap* backdrop = MakeUnlockBackdrop(fGlass, fLayout, fTexts, fScale, fCapsLock);
	fRoot->SetViewBitmap(backdrop, B_FOLLOW_LEFT_TOP, 0);
	delete backdrop;
}
