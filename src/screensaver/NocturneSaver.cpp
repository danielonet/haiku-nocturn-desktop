/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne screen saver: full-screen photos from three groups (night sky,
// lighthouses, winter forest) with a crossfade, and widgets around a large
// clock. Settings come from ~/config/settings/Nocturne/screensaver, written by
// Nocturne Settings.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vector>

#include <AutoLocker.h>
#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Font.h>
#include <Locker.h>
#include <OS.h>
#include <Path.h>
#include <ScreenSaver.h>
#include <String.h>
#include <StringView.h>
#include <TranslationUtils.h>
#include <View.h>

#include "Keymaps.h"
#include "NocturneSettings.h"
#include "NocturneWeather.h"
#include "UnlockDialog.h"

using namespace Nocturne;

static const int32 kGroupCount = 5;
static const char* kGroupDirs[kGroupCount]
	= {"Night sky", "Lighthouses", "Winter forest", "Rain", "Forest"};
static const char* kGroupKeys[kGroupCount]
	= {"night_sky", "lighthouses", "winter_forest", "rain", "forest"};

// Original haiku, written for Nocturne.
static const char* kHaiku[] = {
	"The lamp stays lit\nlong after the ship has gone.\nSalt on the glass.",
	"Snow on every branch.\nThe road forgets its own name\nand keeps going.",
	"Night without a moon.\nMore stars than the sky can hold\nspill into the sea.",
	"Frost on the window.\nSomeone left a cup of tea\nwarm in the dark.",
	"A beam crosses waves.\nNo one waits on the far shore.\nStill it turns, it turns.",
	"Birches in the dusk.\nEach one holds a little light\nthat the sky forgot.",
	"The kettle whispers.\nOutside, the whole sky turns\nover the quiet roof.",
	"Low tide, long shadows.\nThe tower counts its own steps\nup to the lantern.",
	"Pine needles, fresh snow.\nA single fox track crossing\nthe edge of the night.",
	"Comet in the east.\nWe stand with our hands in pockets\nand say nothing, glad.",
	"Rain on the harbor.\nThe lamp makes a small gold road\nthat nobody walks.",
	"The old clock ticks on.\nSnow keeps falling on the roof\nwithout any rush.",
};
static const int32 kHaikuCount = sizeof(kHaiku) / sizeof(kHaiku[0]);

static double
MoonAge()
{
	// Days since a known new moon (2000-01-06 18:14 UTC), modulo the cycle.
	const double kCycle = 29.530588853;
	double days = (difftime(time(NULL), (time_t)947182440)) / 86400.0;
	double age = fmod(days, kCycle);
	return age < 0 ? age + kCycle : age;
}


static const char*
MoonName(double age)
{
	if (age < 1.85)
		return "New moon";
	if (age < 5.54)
		return "Waxing crescent";
	if (age < 9.23)
		return "First quarter";
	if (age < 12.92)
		return "Waxing gibbous";
	if (age < 16.61)
		return "Full moon";
	if (age < 20.30)
		return "Waning gibbous";
	if (age < 23.99)
		return "Last quarter";
	if (age < 27.68)
		return "Waning crescent";
	return "New moon";
}


class NocturneSaver : public BScreenSaver {
public:
	NocturneSaver(BMessage* archive, image_id id)
		:
		BScreenSaver(archive, id),
		fSettings("screensaver"),
		fCurrent(NULL),
		fNext(NULL),
		fOffscreen(NULL),
		fIndex(0),
		fHaiku(0),
		fRunning(false),
		fWatcher(-1),
		fWatching(false),
		fLock("nocturne saver")
	{
	}

	virtual ~NocturneSaver()
	{
		AutoLocker<BLocker> locker(fLock);
		_Free();
	}

	virtual status_t
	InitCheck()
	{
		return B_OK;
	}

	virtual status_t
	StartSaver(BView* view, bool preview)
	{
		AutoLocker<BLocker> locker(fLock);
		fPreview = preview;
		fSettings.Load();
		_ScanImages();
		if (fImages.empty())
			return B_ERROR;
		srand(time(NULL));
		fStarted = time(NULL);
		fHaiku = rand() % kHaikuCount;
		fIndex = rand() % fImages.size();
		BRect b = view->Bounds();
		fSize = b;
		fCurrent = _Load(fImages[fIndex].path, b);
		fSwitchAt = system_time();
		fFadeStart = 0;
		fNext = NULL;
		fRunning = true;
		SetTickSize(preview ? 200000 : 50000);
		if (!preview) {
			fWatching = true;
			fWatcher = spawn_thread(_WatchPasswordWindowEntry, "password glass",
				B_LOW_PRIORITY, this);
			resume_thread(fWatcher);
		}
		return B_OK;
	}

	virtual void
	StopSaver()
	{
		// Draw() may still be running on the saver thread when the host stops the saver
		{
			AutoLocker<BLocker> locker(fLock);
			fRunning = false;
			fWatching = false;
		}
		// the watcher takes the lock, so it is joined without holding it
		if (fWatcher >= 0) {
			status_t result;
			wait_for_thread(fWatcher, &result);
			fWatcher = -1;
		}
		AutoLocker<BLocker> locker(fLock);
		_Free();
	}

	virtual void
	Draw(BView* view, int32 frame)
	{
		AutoLocker<BLocker> locker(fLock);
		if (!fRunning)
			return;

		bigtime_t now = system_time();
		BRect b = view->Bounds();
		bigtime_t interval = static_cast<bigtime_t>(fSettings.GetInt("seconds", 30)) * 1000000;
		bool fade = fSettings.GetBool("fade", true);

		// start loading the next image a few seconds before it is needed
		if (fNext == NULL && fFadeStart == 0 && now - fSwitchAt > interval - 4000000
			&& fImages.size() > 1) {
			fNextIndex = _PickNext();
			fNext = _Load(fImages[fNextIndex].path, b);
		}
		if (fNext != NULL && fFadeStart == 0 && now - fSwitchAt >= interval)
			fFadeStart = now;

		float alpha = 0;
		if (fFadeStart != 0) {
			alpha = fade ? static_cast<float>(now - fFadeStart) / 1500000.0f : 1.0f;
			if (alpha >= 1.0f) {
				delete fCurrent;
				fCurrent = fNext;
				fNext = NULL;
				fIndex = fNextIndex;
				fFadeStart = 0;
				fSwitchAt = now;
				fHaiku = (fHaiku + 1) % kHaikuCount;
				alpha = 0;
			}
		}

		if (fOffscreen == NULL || fOffscreen->Bounds() != b) {
			delete fOffscreen;
			fOffscreen = new BBitmap(b, B_RGB32, true);
			BView* v = new BView(b, "off", B_FOLLOW_NONE, B_WILL_DRAW);
			fOffscreen->AddChild(v);
		}
		BView* off = fOffscreen->ChildAt(0);
		fOffscreen->Lock();
		off->SetHighColor(0, 0, 0);
		off->FillRect(b);
		if (fCurrent != NULL)
			off->DrawBitmap(fCurrent, b);
		if (fNext != NULL && alpha > 0) {
			off->SetDrawingMode(B_OP_ALPHA);
			off->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
			off->SetHighColor(255, 255, 255, static_cast<uint8>(alpha * 255));
			off->DrawBitmap(fNext, b);
			off->SetDrawingMode(B_OP_COPY);
		}
		off->SetDrawingMode(B_OP_COPY);
		_DrawWidgets(off, b);
		off->Sync();
		fOffscreen->Unlock();
		view->DrawBitmap(fOffscreen, B_ORIGIN);
		(void)frame;
	}

	virtual void
	StartConfig(BView* view)
	{
		BStringView* s = new BStringView(BRect(10, 10, 300, 30), NULL, "Nocturne screen saver");
		view->AddChild(s);
		BStringView* t = new BStringView(
			BRect(10, 34, 340, 54), NULL, "Options live in Nocturne Settings > Screen saver.");
		view->AddChild(t);
	}

	virtual void
	SupplyInfo(BMessage*) const
	{
	}

private:
	struct Image {
		BString path;
		BString title;
		BString credit;
		int32 group;
	};

	static int32
	_WatchPasswordWindowEntry(void* self)
	{
		static_cast<NocturneSaver*>(self)->_WatchPasswordWindow();
		return 0;
	}

	// The screen blanker shows its unlock dialog when the user touches the mouse or keyboard,
	// and then stops calling Draw(). This thread dresses the dialog each time it appears, and
	// follows Caps Lock and the button that shows the password while it is up.
	void
	_WatchPasswordWindow()
	{
		UnlockDialog dialog(CurrentKeymapName().String(),
			fSettings.Get("owner_message", "").String(), fSettings.GetBool("haiku", true));
		bool styled = false;
		for (;;) {
			snooze(100000);
			{
				AutoLocker<BLocker> locker(fLock);
				if (!fWatching)
					return;
			}
			BWindow* window = UnlockDialog::Find();
			if (window == NULL || window->LockLooperWithTimeout(100000) != B_OK)
				continue;
			bool shown = !window->IsHidden();
			if (shown && !styled) {
				if (dialog.Arrange(window)) {
					// the last frame that was drawn, so the widgets around the dialog go on
					// behind it
					AutoLocker<BLocker> locker(fLock);
					dialog.SetPhoto(window, fOffscreen);
				}
				styled = true;
			} else if (shown)
				dialog.Update(window);
			else if (styled) {
				dialog.Reset();
				styled = false;
			}
			window->UnlockLooper();
		}
	}

	void
	_Free()
	{
		delete fCurrent;
		fCurrent = NULL;
		delete fNext;
		fNext = NULL;
		delete fOffscreen;
		fOffscreen = NULL;
		fImages.clear();
	}

	// The photos to show. When the weather settings ask for a scene, only that group is shown,
	// whether or not it is ticked in the screen saver page; if none of its photos is installed
	// the ticked groups are shown as usual.
	void
	_ScanImages()
	{
		Settings weather("weather");
		weather.Load();
		WeatherNow now;
		LoadWeatherNow(now);
		BString scene = WeatherScene(weather, now);
		if (scene.Length() > 0) {
			_ScanGroups(scene.String());
			if (!fImages.empty())
				return;
		}
		_ScanGroups(NULL);
	}

	void
	_ScanGroups(const char* only)
	{
		fImages.clear();
		directory_which roots[3] = {B_USER_NONPACKAGED_DATA_DIRECTORY, B_SYSTEM_DATA_DIRECTORY,
			B_USER_DATA_DIRECTORY};
		for (int32 r = 0; r < 3; r++) {
			BPath base;
			if (find_directory(roots[r], &base) != B_OK)
				continue;
			base.Append("artwork/screensaver/nocturne");
			for (int32 g = 0; g < kGroupCount; g++) {
				if (only != NULL ? strcmp(only, kGroupKeys[g]) != 0
								 : !fSettings.GetBool(kGroupKeys[g], g == 0))
					continue;
				BPath dirPath(base);
				dirPath.Append(kGroupDirs[g]);
				BDirectory dir(dirPath.Path());
				entry_ref ref;
				while (dir.GetNextRef(&ref) == B_OK) {
					BString name(ref.name);
					if (!name.IFindLast(".jpg") && !name.IFindLast(".png"))
						continue;
					BPath p(dirPath);
					p.Append(ref.name);
					Image im;
					im.path = p.Path();
					im.group = g;
					BString base2(name);
					base2.Truncate(base2.FindLast('.'));
					int32 open = base2.FindLast('(');
					if (open > 0 && base2.ByteAt(base2.Length() - 1) == ')') {
						base2.CopyInto(im.credit, open + 1, base2.Length() - open - 2);
						base2.Truncate(open);
						base2.Trim();
					}
					im.title = base2;
					fImages.push_back(im);
				}
			}
		}
	}

	int32
	_PickNext()
	{
		if (fImages.size() < 2)
			return 0;
		int32 n;
		// shuffle: any image except the current one
		do {
			n = rand() % fImages.size();
		} while (n == fIndex);
		return n;
	}

	// Darkens the lower half of a photo, more toward the bottom edge, so the text reads on bright
	// photos. It is done once, a row at a time: filling stripes with an alpha color on every frame
	// left a dark line wherever two stripes overlapped.
	void
	_DarkenBottom(BBitmap* bitmap)
	{
		BRect bounds = bitmap->Bounds();
		int32 height = static_cast<int32>(bounds.Height()) + 1;
		int32 width = static_cast<int32>(bounds.Width()) + 1;
		int32 top = height / 2;
		uint8* bits = static_cast<uint8*>(bitmap->Bits());
		for (int32 y = top; y < height; y++) {
			// the share of the color that is kept: all at the middle, 57% at the bottom
			float amount = 110.0f / 255.0f * (y - top + 1) / (height - top);
			uint32 keep = static_cast<uint32>((1.0f - amount) * 256);
			uint8* row = bits + y * bitmap->BytesPerRow();
			for (int32 x = 0; x < width; x++) {
				row[x * 4] = (row[x * 4] * keep) >> 8;
				row[x * 4 + 1] = (row[x * 4 + 1] * keep) >> 8;
				row[x * 4 + 2] = (row[x * 4 + 2] * keep) >> 8;
			}
		}
	}

	BBitmap*
	_Load(const BString& path, BRect target)
	{
		BBitmap* raw = BTranslationUtils::GetBitmap(path.String());
		if (raw == NULL)
			return NULL;
		// scale to cover the screen once, so each frame is a plain blit
		BBitmap* scaled = new BBitmap(target, B_RGB32, true);
		BView* v = new BView(target, "s", B_FOLLOW_NONE, B_WILL_DRAW);
		scaled->AddChild(v);
		scaled->Lock();
		BRect src = raw->Bounds();
		float sx = target.Width() / src.Width(), sy = target.Height() / src.Height();
		float s = sx > sy ? sx : sy;
		float w = src.Width() * s, h = src.Height() * s;
		BRect dest((target.Width() - w) / 2, (target.Height() - h) / 2, (target.Width() + w) / 2,
			(target.Height() + h) / 2);
		v->SetHighColor(0, 0, 0);
		v->FillRect(target);
		v->DrawBitmap(raw, src, dest, B_FILTER_BITMAP_BILINEAR);
		v->Sync();
		scaled->Unlock();
		delete raw;
		// flatten: a plain bitmap without a view, cheaper to blit
		BBitmap* flat = new BBitmap(target, B_RGB32);
		memcpy(flat->Bits(), scaled->Bits(),
			flat->BitsLength() < scaled->BitsLength() ? flat->BitsLength() : scaled->BitsLength());
		delete scaled;
		_DarkenBottom(flat);
		return flat;
	}

	void
	_Text(BView* v, const char* text, BPoint at, float size, rgb_color c, bool bold = false,
		bool light = false)
	{
		BFont f(bold ? be_bold_font : be_plain_font);
		f.SetSize(size);
		if (light)
			f.SetFace(B_REGULAR_FACE);
		v->SetFont(&f);
		v->SetHighColor(c);
		v->DrawString(text, at);
	}

	void
	_DrawWidgets(BView* v, BRect b)
	{
		float m = b.Width() * 0.04f;
		rgb_color white = {240, 242, 246, 255};
		rgb_color soft = {200, 206, 216, 255};
		float s = b.Width() / 1440.0f;
		if (s < 0.5f)
			s = 0.5f;
		time_t now = time(NULL);
		struct tm t;
		localtime_r(&now, &t);
		char buffer[64];

		if (fSettings.GetBool("clock", true)) {
			strftime(buffer, sizeof(buffer), "%H:%M", &t);
			_Text(v, buffer, BPoint(m, b.bottom - 120 * s), 104 * s, white, false, true);
			strftime(buffer, sizeof(buffer), "%A, %B %-d", &t);
			_Text(v, buffer, BPoint(m + 4, b.bottom - 84 * s), 20 * s, soft);
		}
		float y = b.bottom - 56 * s;
		if (fSettings.GetBool("moon", true)) {
			double age = MoonAge();
			double illum = (1 - cos(2 * M_PI * age / 29.530588853)) / 2 * 100;
			snprintf(buffer, sizeof(buffer), "%s, %d%% lit", MoonName(age),
				static_cast<int32>(illum + 0.5));
			_Text(v, buffer, BPoint(m + 4, y), 14 * s, soft);
			y += 20 * s;
		}
		if (fSettings.GetBool("away_since", true)) {
			struct tm st;
			localtime_r(&fStarted, &st);
			strftime(buffer, sizeof(buffer), "Away since %H:%M", &st);
			_Text(v, buffer, BPoint(b.right - 220 * s, 48 * s), 14 * s, soft);
		}
		if (fSettings.GetBool("haiku", true)) {
			BString h(kHaiku[fHaiku]);
			float hy = 56 * s;
			int32 start = 0;
			while (start <= h.Length()) {
				int32 nl = h.FindFirst('\n', start);
				if (nl < 0)
					nl = h.Length();
				BString line;
				h.CopyInto(line, start, nl - start);
				_Text(v, line.String(), BPoint(m, hy), 16 * s, white);
				hy += 22 * s;
				start = nl + 1;
			}
		}
		// owner message, bottom center
		BString owner = fSettings.Get("owner_message", "");
		if (owner.Length() > 0) {
			BFont f(be_plain_font);
			f.SetSize(15 * s);
			float w = f.StringWidth(owner.String());
			_Text(v, owner.String(), BPoint((b.Width() - w) / 2, b.bottom - 28 * s), 15 * s, white);
		}
		// group, credit, progress line, bottom right
		if (fSettings.GetBool("credit", true) && fIndex < static_cast<int32>(fImages.size())) {
			const Image& im = fImages[fIndex];
			BFont f(be_plain_font);
			f.SetSize(13 * s);
			BString name(kGroupDirs[im.group]);
			float w = f.StringWidth(name.String());
			_Text(
				v, name.String(), BPoint(b.right - m - w, b.bottom - 52 * s), 13 * s, white, true);
			BString credit(im.title);
			if (im.credit.Length() > 0)
				credit << " \xE2\x80\x94 " << im.credit;
			float cw = f.StringWidth(credit.String());
			if (cw > b.Width() * 0.4f) {
				TruncateStringIn(credit, f, b.Width() * 0.4f);
				cw = f.StringWidth(credit.String());
			}
			_Text(v, credit.String(), BPoint(b.right - m - cw, b.bottom - 32 * s), 12 * s, soft);
			// progress line
			bigtime_t interval = static_cast<bigtime_t>(fSettings.GetInt("seconds", 30)) * 1000000;
			float p = static_cast<float>(system_time() - fSwitchAt) / static_cast<float>(interval);
			if (p > 1)
				p = 1;
			float lw = 160 * s;
			v->SetHighColor(255, 255, 255, 60);
			v->SetDrawingMode(B_OP_ALPHA);
			v->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
			v->FillRect(BRect(b.right - m - lw, b.bottom - 16 * s, b.right - m, b.bottom - 15 * s));
			v->SetHighColor(224, 160, 16, 255);
			v->FillRect(BRect(
				b.right - m - lw, b.bottom - 16 * s, b.right - m - lw + lw * p, b.bottom - 15 * s));
			v->SetDrawingMode(B_OP_COPY);
		}
	}

	static void
	TruncateStringIn(BString& s, const BFont& f, float width)
	{
		while (s.Length() > 4 && f.StringWidth(s.String()) > width)
			s.Truncate(s.Length() - 4);
		s << "...";
	}

	Settings fSettings;
	std::vector<Image> fImages;
	BBitmap* fCurrent;
	BBitmap* fNext;
	BBitmap* fOffscreen;
	int32 fIndex, fNextIndex, fHaiku;
	bigtime_t fSwitchAt, fFadeStart;
	time_t fStarted;
	BRect fSize;
	bool fPreview;
	bool fRunning;
	thread_id fWatcher;
	bool fWatching;
	BLocker fLock;
};


extern "C" _EXPORT BScreenSaver*
instantiate_screen_saver(BMessage* message, image_id image)
{
	return new NocturneSaver(message, image);
}
