/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Test harness: shows a Nocturne saver add-on in a window, as the ScreenSaver
// preferences preview does. Usage: saver_test /path/to/Nocturne

#include <image.h>
#include <stdio.h>

#include <Application.h>
#include <ScreenSaver.h>
#include <View.h>
#include <Window.h>

class SaverView : public BView {
public:
	SaverView(BRect f, BScreenSaver* saver)
		:
		BView(f, "v", B_FOLLOW_ALL, B_WILL_DRAW | B_PULSE_NEEDED),
		fSaver(saver),
		fFrame(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual void
	AttachedToWindow()
	{
		Window()->SetPulseRate(fSaver->TickSize());
		printf("start: %s\n", strerror(fSaver->StartSaver(this, false)));
	}

	virtual void
	Pulse()
	{
		LockLooper();
		fSaver->Draw(this, fFrame++);
		UnlockLooper();
	}

	virtual void
	Draw(BRect)
	{
		fSaver->Draw(this, fFrame++);
	}

private:
	BScreenSaver* fSaver;
	int32 fFrame;
};


int
main(int argc, char** argv)
{
	BApplication app("application/x-vnd.Nocturne-SaverTest");
	image_id img = load_add_on(argv[1]);
	if (img < 0) {
		printf("load failed\n");
		return 1;
	}
	BScreenSaver* (*inst)(BMessage*, image_id);
	if (get_image_symbol(img, "instantiate_screen_saver", B_SYMBOL_TYPE_TEXT, (void**)&inst)
		!= B_OK) {
		printf("no symbol\n");
		return 1;
	}
	BScreenSaver* saver = inst(NULL, img);
	BWindow* w = new BWindow(BRect(0, 0, 1023, 767), "saver test", B_NO_BORDER_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_RESIZABLE);
	w->AddChild(new SaverView(w->Bounds(), saver));
	w->Show();
	app.Run();
	return 0;
}
