/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Settings: one app for every part of the desktop. Pages for
// Appearance, Layout, Launcher, Screen saver, Apps and Reset. Changes apply
// right away. Settings live in ~/config/settings/Nocturne, one file per
// component, watched by the component that reads it.

#include <algorithm>
#include <ctype.h>
#include <image.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <vector>

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Box.h>
#include <Button.h>
#include <CardLayout.h>
#include <CheckBox.h>
#include <DecoratorPrivate.h>
#include <FindDirectory.h>
#include <Directory.h>
#include <Entry.h>
#include <FilePanel.h>
#include <Font.h>
#include <InterfacePrivate.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <LocaleRoster.h>
#include <Menu.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <NodeInfo.h>
#include <OS.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <Roster.h>
#include <Screen.h>
#include <ScreenSaver.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <Slider.h>
#include <StringView.h>
#include <TextControl.h>
#include <TranslationUtils.h>
#include <View.h>
#include <Window.h>

#include "NocturneApps.h"
#include "NocturneFonts.h"
#include "NocturneLog.h"
#include "NocturnePaths.h"
#include "NocturnePalette.h"
#include "NocturneSettings.h"
#include "NocturneWeather.h"
#include "PlacePicker.h"

using namespace Nocturne;

static const char* kSignature = "application/x-vnd.Nocturne-Settings";
// the dock runs under the Deskbar's signature (see Dock.cpp), so it is started by path
static const char* kDockSignature = "application/x-vnd.Be-TSKB";
static const char* kLauncherSignature = "application/x-vnd.Nocturne-Launcher";

static const int32 kInstallRows = 5;


enum {
	kMsgPage = 'page',
	kMsgSearch = 'srch',
	kMsgPalette = 'palt',
	kMsgAppearanceDefaults = 'apdf',
	kMsgApplyAll = 'apal',
	kMsgAccent = 'accn',
	kMsgFontSet = 'fset',
	kMsgNocturneLook = 'nlok',
	kMsgLayout = 'layo',
	kMsgSaver = 'sver',
	kMsgSaverInterval = 'sint',
	kMsgLauncher = 'lnch',
	kMsgDockSize = 'dksz',
	kMsgDockHide = 'dkhd',
	kMsgWeatherToggle = 'wtgl',
	kMsgWeatherFind = 'wfnd',
	kMsgWeatherOption = 'wopt',
	kMsgWeatherRefresh = 'wrfr',
	kMsgWeatherDone = 'wdon',
	kMsgShowPage = 'shpg',
	kMsgOwner = 'ownr',
	kMsgSaverTest = 'stst',
	kMsgTurnOn = 'tnon',
	kMsgDockTransparency = 'dktr',
	kMsgTopBarTransparency = 'tbtr',
	kMsgInstall = 'inst',
	kMsgInstallProgress = 'ipro',
	kMsgInstallDone = 'idon',
	kMsgResetDefaults = 'rdef',
	kMsgResetStock = 'rstk',
	kMsgRemove = 'rmov',
	kMsgWallpaperPick = 'wlpk',
	kMsgWallpaperOther = 'wlot',
	kMsgWallpaperFile = 'wlfl',
	kMsgWallpaperDefault = 'wldf'
};

static const int32 kDesktops = 4;


static void
ApplyNocturneLook(bool nocturne)
{
	BPath decor, look;
	FindNocturneFile("add-ons/decorators/Nocturne", decor);
	FindNocturneFile("add-ons/control_look/NocturneControlLook", look);
	BPrivate::set_decorator(BString(nocturne ? decor.Path() : "Default"));
	BPrivate::set_control_look(BString(nocturne ? look.Path() : ""));
}


// The Nocturne wallpaper folder's Milky Way photo, or a random photo of that folder when the
// Milky Way is not in it. Returns false when the folder has no photo at all.
static bool
NocturneWallpaperPath(BPath& photo)
{
	BPath folder;
	FindNocturneFile("data/artwork/wallpaper/nocturne", folder);
	photo = folder;
	photo.Append("Milky Way (Brett Ritchie).jpg");
	if (BEntry(photo.Path()).Exists())
		return true;

	std::vector<BString> photos;
	BDirectory directory(folder.Path());
	BEntry entry;
	char name[B_FILE_NAME_LENGTH];
	while (directory.GetNextEntry(&entry) == B_OK) {
		BString text;
		if (entry.GetName(name) == B_OK) {
			text = name;
			if (text.IFindLast(".jpg") == text.Length() - 4
				|| text.IFindLast(".png") == text.Length() - 4)
				photos.push_back(text);
		}
	}
	if (photos.empty())
		return false;
	photo = folder;
	srand(static_cast<unsigned int>(system_time()));
	photo.Append(photos[rand() % photos.size()].String());
	return true;
}


// The pictures in the Nocturne wallpaper folder, by name: the four desktops first.
static void
ListWallpapers(std::vector<BPath>& pictures)
{
	BPath folder;
	FindNocturneFile("data/artwork/wallpaper/nocturne", folder);
	BDirectory directory(folder.Path());
	BEntry entry;
	char name[B_FILE_NAME_LENGTH];
	std::vector<BString> names;
	while (directory.GetNextEntry(&entry) == B_OK) {
		if (entry.GetName(name) != B_OK)
			continue;
		BString text = name;
		if (text.IFindLast(".jpg") == text.Length() - 4
			|| text.IFindLast(".png") == text.Length() - 4)
			names.push_back(text);
	}
	std::sort(names.begin(), names.end(),
		[](const BString& a, const BString& b) { return a.Compare(b) < 0; });
	for (size_t i = 0; i < names.size(); i++) {
		BPath picture(folder.Path());
		picture.Append(names[i].String());
		pictures.push_back(picture);
	}
}


// The picture of each desktop: the user's choice, else the Nocturne desktop of that number.
// Returns false when the choice of a desktop is missing and the folder has no such picture.
static bool
WallpaperChoices(BPath choices[])
{
	Settings wallpaper("wallpaper");
	wallpaper.Load();
	BPath folder;
	FindNocturneFile("data/artwork/wallpaper/nocturne", folder);
	static const char* const kDefaults[kDesktops] = {"Nocturne Desktop 1 - Relief.jpg",
		"Nocturne Desktop 2 - Drift.jpg", "Nocturne Desktop 3 - Veins.jpg",
		"Nocturne Desktop 4 - Sprout.jpg"};
	bool complete = true;
	for (int32 i = 0; i < kDesktops; i++) {
		BString key("desktop");
		key << i + 1;
		BString chosen = wallpaper.Get(key.String(), "");
		if (chosen.Length() > 0 && BEntry(chosen.String()).Exists()) {
			choices[i].SetTo(chosen.String());
			continue;
		}
		choices[i].SetTo(folder.Path());
		choices[i].Append(kDefaults[i]);
		if (!BEntry(choices[i].Path()).Exists())
			complete = false;
	}
	return complete;
}


// Haiku's own logo on blue, or a Nocturne photo. The work is done by nocturne_wallpaper, which
// writes the Desktop folder's background attribute like Backgrounds.
static void
ApplyNocturneWallpaper(bool nocturne)
{
	BPath tool;
	FindNocturneFile("bin/nocturne_wallpaper", tool);
	BString command("'");
	command << tool.Path() << "' ";
	if (nocturne) {
		BPath choices[kDesktops];
		if (WallpaperChoices(choices)) {
			for (int32 i = 0; i < kDesktops; i++)
				command << "'" << choices[i].Path() << "' ";
		} else {
			BPath photo;
			if (!NocturneWallpaperPath(photo))
				return;
			command << "'" << photo.Path() << "'";
		}
	} else
		command << "stock";
	system(command.String());
}


// Runs one of the tools the installer put in non-packaged/bin.
static void
RunNocturneTool(const char* tool, const char* arguments = "")
{
	BString relative("bin/");
	relative << tool;
	BPath path;
	FindNocturneFile(relative.String(), path);
	BString command("'");
	command << path.Path() << "' " << arguments;
	system(command.String());
}


// The launcher waits in the background for its shortcut, as nocturne_start starts it at login.
static void
StartLauncher()
{
	if (be_roster->IsRunning(kLauncherSignature))
		return;
	BPath path;
	FindNocturneFile("apps/Nocturne/NocturneLauncher", path);
	BString command("'");
	command << path.Path() << "' --hidden &";
	system(command.String());
}


static void
QuitApp(const char* signature)
{
	BMessenger(signature).SendMessage(B_QUIT_REQUESTED);
}


// Waits until the application with this signature runs or has quit. The dock and the Deskbar
// share a signature, so starting one right after stopping the other would look at the old one.
static void
WaitForApplication(const char* signature, bool running, int32 tenthsOfSeconds = 50)
{
	for (int32 i = 0; i < tenthsOfSeconds && be_roster->IsRunning(signature) != running; i++)
		snooze(100000);
}


// The Deskbar is a launch_daemon service, so quitting it only makes the daemon
// start it again. launch_roster stop/start keeps it stopped or brings it back.
static void
ApplyNocturneLayout(bool dock)
{
	if (dock) {
		system("launch_roster stop x-vnd.Be-TSKB");
		WaitForApplication(kDockSignature, false, 20);

		// A Deskbar that was started by hand is not the service's job, so stopping the job
		// leaves it running. It is asked to quit instead.
		if (be_roster->IsRunning(kDockSignature)) {
			QuitApp(kDockSignature);
			WaitForApplication(kDockSignature, false);
		}
		BPath dockPath;
		FindNocturneFile("apps/Nocturne/NocturneDock", dockPath);
		entry_ref dockRef;
		if (get_ref_for_path(dockPath.Path(), &dockRef) == B_OK)
			be_roster->Launch(&dockRef);
	} else {
		QuitApp(kDockSignature);
		WaitForApplication(kDockSignature, false);
		system("launch_roster start x-vnd.Be-TSKB");
		WaitForApplication(kDockSignature, true, 20);

		// After "launch_roster stop" the service can stay idle and not start again: then the
		// Deskbar is started like any application, so the stock menu always comes back.
		if (!be_roster->IsRunning(kDockSignature)) {
			BPath deskbarPath;
			find_directory(B_SYSTEM_DIRECTORY, &deskbarPath);
			deskbarPath.Append("Deskbar");
			entry_ref deskbarRef;
			if (get_ref_for_path(deskbarPath.Path(), &deskbarRef) == B_OK)
				be_roster->Launch(&deskbarRef);
		}
	}
}


// True when every package of the space separated list is installed, in the system or the user's
// packages folder.
static bool
PackagesInstalled(const char* packages)
{
	BString list(packages);
	int32 start = 0;
	while (start < list.Length()) {
		int32 end = list.FindFirst(' ', start);
		if (end < 0)
			end = list.Length();
		BString prefix;
		list.CopyInto(prefix, start, end - start);
		prefix << "-";
		start = end + 1;

		bool found = false;
		directory_which folders[] = {B_SYSTEM_PACKAGES_DIRECTORY, B_USER_PACKAGES_DIRECTORY};
		for (int32 i = 0; i < 2 && !found; i++) {
			BPath path;
			if (find_directory(folders[i], &path) != B_OK)
				continue;
			BDirectory directory(path.Path());
			BEntry entry;
			char name[B_FILE_NAME_LENGTH];
			while (!found && directory.GetNextEntry(&entry) == B_OK) {
				if (entry.GetName(name) == B_OK
					&& strncmp(name, prefix.String(), prefix.Length()) == 0) {
					found = true;
				}
			}
		}
		if (!found)
			return false;
	}
	return true;
}


// Runs pkgman without a terminal and reports what it prints to the window: each finished line
// as the status text and, when the line has a percentage, the progress. pkgman redraws its
// progress with carriage returns, so those end a line too.
struct InstallJob {
	BMessenger	target;
	BString		packages;
};


static int32
InstallPackages(void* data)
{
	InstallJob* job = static_cast<InstallJob*>(data);

	BString command("pkgman install -y ");
	command << job->packages << " 2>&1";
	FILE* output = popen(command.String(), "r");
	if (output == NULL) {
		BMessage done(kMsgInstallDone);
		done.AddInt32("status", -1);
		done.AddString("text", "Could not start pkgman.");
		job->target.SendMessage(&done);
		delete job;
		return 0;
	}

	BString line, lastText;
	// 0: plain text, 1: after ESC, 2: inside a [ sequence up to its final letter
	int32 escape = 0;
	for (;;) {
		int character = fgetc(output);
		bool finished = character == EOF || character == '\n' || character == '\r';
		if (!finished) {
			// drop the color and cursor sequences pkgman may print
			if (escape == 0 && character == 27)
				escape = 1;
			else if (escape == 1)
				escape = character == '[' ? 2 : 0;
			else if (escape == 2)
				escape = isalpha(character) ? 0 : 2;
			else
				line << static_cast<char>(character);
		}
		if (finished && line.Trim().Length() > 0) {
			line.Trim();
			BMessage progress(kMsgInstallProgress);
			progress.AddString("text", line.String());
			int32 percent = line.FindFirst('%');
			if (percent > 0) {
				int32 begin = percent;
				while (begin > 0 && isdigit(line.ByteAt(begin - 1)))
					begin--;
				if (begin < percent)
					progress.AddFloat("percent", atof(line.String() + begin));
			}
			job->target.SendMessage(&progress);
			lastText = line;
			line = "";
		}
		if (character == EOF)
			break;
	}

	int result = pclose(output);
	BMessage done(kMsgInstallDone);
	done.AddInt32("status", WIFEXITED(result) ? WEXITSTATUS(result) : -1);
	done.AddString("text", lastText.String());
	job->target.SendMessage(&done);
	delete job;
	return 0;
}


// The small picture in front of a page name in the list.
static void
DrawPageGlyph(BView* view, int32 page, BRect box, rgb_color color)
{
	BPoint center((box.left + box.right) / 2, (box.top + box.bottom) / 2);
	view->SetHighColor(color);
	view->SetPenSize(1.4f);
	switch (page) {
		case 0:
			view->StrokeEllipse(center, 7, 7);
			view->FillEllipse(BPoint(center.x - 3, center.y - 2), 1.3f, 1.3f);
			view->FillEllipse(BPoint(center.x + 2, center.y - 3), 1.3f, 1.3f);
			view->FillEllipse(BPoint(center.x + 3, center.y + 2), 1.3f, 1.3f);
			break;
		case 1:
			view->StrokeRoundRect(box.InsetByCopy(1, 1), 2, 2);
			view->StrokeLine(BPoint(box.left + 6, box.top + 1),
				BPoint(box.left + 6, box.bottom - 1));
			view->StrokeLine(BPoint(box.left + 6, box.top + 7), BPoint(box.right - 1, box.top + 7));
			break;
		case 2:
			view->StrokeRoundRect(box.InsetByCopy(1, 2), 2, 2);
			view->FillTriangle(BPoint(box.left + 3, box.bottom - 3),
				BPoint(box.left + 7, box.top + 7), BPoint(box.left + 11, box.bottom - 3));
			view->FillEllipse(BPoint(box.right - 4, box.top + 6), 1.5f, 1.5f);
			break;
		case 3:
			view->StrokeEllipse(center, 3.5f, 3.5f);
			for (int32 i = 0; i < 8; i++) {
				float angle = i * 3.14159f / 4;
				view->StrokeLine(
					BPoint(center.x + cosf(angle) * 5.5f, center.y + sinf(angle) * 5.5f),
					BPoint(center.x + cosf(angle) * 8, center.y + sinf(angle) * 8));
			}
			break;
		case 4:
			view->StrokeTriangle(BPoint(center.x, box.top), BPoint(box.right - 3, box.bottom - 3),
				BPoint(box.left + 3, box.bottom - 3));
			view->StrokeLine(BPoint(box.left + 1, box.bottom), BPoint(box.right - 1, box.bottom));
			break;
		case 5:
			view->StrokeRoundRect(BRect(box.left + 1, box.top + 2, box.right - 1, box.bottom - 5),
				2, 2);
			view->StrokeLine(BPoint(center.x, box.bottom - 5), BPoint(center.x, box.bottom - 1));
			view->StrokeLine(BPoint(center.x - 3, box.bottom - 1),
				BPoint(center.x + 3, box.bottom - 1));
			break;
		case 6:
			for (int32 row = 0; row < 3; row++) {
				for (int32 column = 0; column < 3; column++) {
					view->FillEllipse(BPoint(center.x - 5 + column * 5, center.y - 5 + row * 5),
						1.4f, 1.4f);
				}
			}
			break;
		default:
			view->StrokeArc(center, 6, 6, 60, 280);
			view->FillTriangle(BPoint(center.x + 2, center.y - 9),
				BPoint(center.x + 2, center.y - 3), BPoint(center.x + 7, center.y - 6));
			break;
	}
	view->SetPenSize(1);
}


// A row of the page list: the page's picture and name, with a filled amber bar when it is chosen.
class PageItem : public BStringItem {
public:
	PageItem(const char* name, int32 page)
		:
		BStringItem(name),
		fPage(page)
	{
	}

	virtual void
	Update(BView* owner, const BFont* font)
	{
		BStringItem::Update(owner, font);
		SetHeight(34);
	}

	virtual void
	DrawItem(BView* owner, BRect frame, bool complete)
	{
		rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		owner->SetLowColor(background);
		owner->FillRect(frame, B_SOLID_LOW);
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		if (IsSelected()) {
			rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
			owner->SetHighColor(accent);
			owner->FillRoundRect(frame.InsetByCopy(6, 2), 5, 5);
			text = accent.Brightness() > 127 ? make_color(30, 24, 10) : make_color(255, 255, 255);
		}

		BRect box(frame.left + 18, 0, frame.left + 34, 0);
		box.top = frame.top + (frame.Height() - 16) / 2;
		box.bottom = box.top + 16;
		DrawPageGlyph(owner, fPage, box, text);

		font_height height;
		owner->GetFontHeight(&height);
		owner->SetHighColor(text);
		owner->DrawString(Text(), BPoint(frame.left + 46,
			frame.top + (frame.Height() + height.ascent - height.descent) / 2));
		owner->SetDrawingMode(B_OP_COPY);
	}

private:
	int32 fPage;
};


// An application's icon, a little larger than the text, for the rows of a list of options.
class IconView : public BView {
public:
	IconView(const entry_ref& ref, int32 size = 24)
		:
		BView("icon", B_WILL_DRAW),
		fIcon(NULL)
	{
		BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
		if (BNodeInfo::GetTrackerIcon(&ref, icon, static_cast<icon_size>(size)) == B_OK)
			fIcon = icon;
		else
			delete icon;
		SetExplicitMinSize(BSize(size, size));
		SetExplicitMaxSize(BSize(size, size));
		SetExplicitPreferredSize(BSize(size, size));
	}

	virtual ~IconView()
	{
		delete fIcon;
	}

	virtual void
	Draw(BRect updateRect)
	{
		SetHighUIColor(B_PANEL_BACKGROUND_COLOR);
		FillRect(Bounds());
		if (fIcon != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			DrawBitmap(fIcon, BPoint(0, 0));
			SetDrawingMode(B_OP_COPY);
		}
	}

private:
	BBitmap*	fIcon;
};


// The flag of a country, small, for the place on the Weather page.
class FlagView : public BView {
public:
	FlagView()
		:
		BView("flag", B_WILL_DRAW),
		fFlag(NULL)
	{
		SetExplicitMinSize(BSize(18, 18));
		SetExplicitMaxSize(BSize(18, 18));
		SetExplicitPreferredSize(BSize(18, 18));
	}

	virtual ~FlagView()
	{
		delete fFlag;
	}

	void
	SetCountry(const char* code)
	{
		delete fFlag;
		fFlag = NULL;
		if (code[0] != '\0') {
			BBitmap* flag = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32);
			if (BLocaleRoster::Default()->GetFlagIconForCountry(flag, code) == B_OK)
				fFlag = flag;
			else
				delete flag;
		}
		Invalidate();
	}

	virtual void
	Draw(BRect updateRect)
	{
		SetHighUIColor(B_PANEL_BACKGROUND_COLOR);
		FillRect(Bounds());
		if (fFlag != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			DrawBitmap(fFlag, BPoint(1, 1));
			SetDrawingMode(B_OP_COPY);
		}
	}

private:
	BBitmap*	fFlag;
};


// A progress bar in the palette's colors; BStatusBar draws its own light bar.
class ProgressBar : public BView {
public:
	ProgressBar()
		:
		BView("progress", B_WILL_DRAW),
		fPercent(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(B_SIZE_UNSET, 10));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 10));
		SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 10));
	}

	void
	SetTo(float percent)
	{
		fPercent = std::max(0.0f, std::min(100.0f, percent));
		Invalidate();
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		SetDrawingMode(B_OP_COPY);
		SetLowColor(background);
		FillRect(Bounds(), B_SOLID_LOW);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

		// the bar of the design: a dark rounded track with an amber fill
		BRect track = Bounds();
		SetHighColor(text.red, text.green, text.blue, 14);
		FillRoundRect(track, 4, 4);
		if (fPercent > 0) {
			BRect fill = track;
			fill.right = fill.left + std::max(track.Height(), floorf(track.Width() * fPercent / 100));
			SetHighUIColor(B_CONTROL_HIGHLIGHT_COLOR);
			FillRoundRect(fill, 4, 4);
		}
		SetHighColor(mix_color(background, text, 70));
		StrokeRoundRect(track.InsetByCopy(0.5f, 0.5f), 4, 4);
	}

private:
	float	fPercent;
};


// Shows the Nocturne screen saver on the whole screen, with the settings as they are now, the
// way the screen blanker would. A key or a click ends it.
class SaverTestView : public BView {
public:
	SaverTestView(BRect frame, BScreenSaver* saver)
		:
		BView(frame, "saver test", B_FOLLOW_ALL, B_WILL_DRAW | B_PULSE_NEEDED),
		fSaver(saver),
		fFrame(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual void
	AttachedToWindow()
	{
		MakeFocus(true);
		Window()->SetPulseRate(fSaver->TickSize());
		fSaver->StartSaver(this, false);
	}

	virtual void
	DetachedFromWindow()
	{
		fSaver->StopSaver();
	}

	virtual void
	Pulse()
	{
		fSaver->Draw(this, fFrame++);
	}

	virtual void
	Draw(BRect)
	{
		fSaver->Draw(this, fFrame++);
	}

	virtual void
	KeyDown(const char*, int32)
	{
		Window()->PostMessage(B_QUIT_REQUESTED);
	}

	virtual void
	MouseDown(BPoint)
	{
		Window()->PostMessage(B_QUIT_REQUESTED);
	}

private:
	BScreenSaver*	fSaver;
	int32			fFrame;
};


class SaverTestWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "SaverTestWindow")
	SaverTestWindow(BScreenSaver* saver, image_id image)
		:
		BWindow(BScreen().Frame(), "Nocturne screen saver", B_NO_BORDER_WINDOW_LOOK,
			B_MODAL_ALL_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_MOVABLE | B_NOT_ZOOMABLE),
		fSaver(saver),
		fImage(image)
	{
		AddChild(new SaverTestView(Bounds(), saver));
		be_app->HideCursor();
	}

	virtual
	~SaverTestWindow()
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

	// Loads the installed saver add-on. Returns NULL when it is not installed.
	static SaverTestWindow*
	Create()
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

private:
	BScreenSaver*	fSaver;
	image_id		fImage;
};


// The first time Nocturne Settings runs without Nocturne switched on, as after installing the
// package: the splash picture and a button that turns Nocturne on.
class SplashView : public BView {
public:
	SplashView(BBitmap* picture)
		:
		BView("splash", B_WILL_DRAW),
		fPicture(picture)
	{
		SetExplicitMinSize(BSize(560, 315));
		SetExplicitMaxSize(BSize(560, 315));
		SetExplicitPreferredSize(BSize(560, 315));
	}

	virtual
	~SplashView()
	{
		delete fPicture;
	}

	virtual void
	Draw(BRect)
	{
		SetHighColor(8, 10, 22);
		FillRect(Bounds());
		if (fPicture != NULL)
			DrawBitmap(fPicture, fPicture->Bounds(), Bounds(), B_FILTER_BITMAP_BILINEAR);
	}

private:
	BBitmap*	fPicture;
};


class WelcomeWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "WelcomeWindow")
	WelcomeWindow(BMessenger target)
		:
		BWindow(BRect(0, 0, 10, 10), "Welcome to Nocturne", B_TITLED_WINDOW,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS),
		fTarget(target)
	{
		BPath path;
		BBitmap* picture = NULL;
		if (FindNocturneFile("data/artwork/nocturne/splash.png", path))
			picture = BTranslationUtils::GetBitmap(path.Path());

		BButton* later = new BButton("Not now", new BMessage(B_QUIT_REQUESTED));
		BButton* turnOn = new BButton("Turn on Nocturne", new BMessage(kMsgTurnOn));
		turnOn->MakeDefault(true);

		BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
			.Add(new SplashView(picture))
			.AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING)
				.SetInsets(B_USE_WINDOW_SPACING)
				.Add(new BStringView(NULL,
					"Nocturne is installed. Turn it on to switch this desktop to the Nocturne look."))
				.Add(new BStringView(NULL,
					"You can go back to stock Haiku any time: Settings > Reset."))
				.AddGroup(B_HORIZONTAL)
					.AddGlue()
					.Add(later)
					.Add(turnOn)
				.End()
			.End();
		CenterOnScreen();
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		if (message->what == kMsgTurnOn) {
			fTarget.SendMessage(kMsgTurnOn);
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
		BWindow::MessageReceived(message);
	}

private:
	BMessenger	fTarget;
};


static const float kPillWidth = 34;
static const float kPillHeight = 18;


// An on/off option drawn as the toggle of the design: a dark pill with a knob
// that sits on the right, in amber, when the option is on.
class ToggleSwitch : public BCheckBox {
public:
	ToggleSwitch(const char* label, BMessage* message)
		:
		BCheckBox(label, message)
	{
	}

	virtual void
	GetPreferredSize(float* _width, float* _height)
	{
		font_height height;
		GetFontHeight(&height);
		if (_width != NULL)
			*_width = kPillWidth + 10 + ceilf(StringWidth(Label())) + 2;
		if (_height != NULL)
			*_height = std::max(kPillHeight, ceilf(height.ascent + height.descent)) + 4;
	}

	virtual BSize
	MinSize()
	{
		BSize size;
		GetPreferredSize(&size.width, &size.height);
		return size;
	}

	virtual BSize
	MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, MinSize().height);
	}

	// BCheckBox invalidates only the square of a check box when it changes, which is a part of
	// the pill. The rest of the pill kept the old knob, so a change repaints the whole view.
	virtual void
	SetValue(int32 value)
	{
		BCheckBox::SetValue(value);
		Invalidate();
	}

	virtual void
	SetEnabled(bool enabled)
	{
		BCheckBox::SetEnabled(enabled);
		Invalidate();
	}

	virtual void
	MakeFocus(bool focus = true)
	{
		BCheckBox::MakeFocus(focus);
		Invalidate();
	}

	virtual void
	MouseDown(BPoint where)
	{
		BCheckBox::MouseDown(where);
		Invalidate();
	}

	virtual void
	MouseUp(BPoint where)
	{
		BCheckBox::MouseUp(where);
		Invalidate();
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		bool on = Value() == B_CONTROL_ON;
		bool disabled = !IsEnabled();

		SetLowColor(background);
		FillRect(Bounds(), B_SOLID_LOW);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

		float top = floorf((Bounds().Height() - kPillHeight) / 2);
		BRect pill(1, top, kPillWidth, top + kPillHeight);
		rgb_color outline = on ? accent : mix_color(background, text, 90);
		if (disabled)
			outline = mix_color(background, text, 50);
		if (IsFocus())
			outline = accent;

		SetHighColor(text.red, text.green, text.blue, 14);
		FillRoundRect(pill, kPillHeight / 2, kPillHeight / 2);
		SetHighColor(outline);
		SetPenSize(1.5f);
		StrokeRoundRect(pill.InsetByCopy(0.5f, 0.5f), kPillHeight / 2, kPillHeight / 2);

		float knob = kPillHeight - 8;
		float left = on ? pill.right - 4 - knob : pill.left + 4;
		rgb_color knobColor = on ? accent : mix_color(background, text, 160);
		if (disabled)
			knobColor = mix_color(background, text, 70);
		SetHighColor(knobColor);
		FillEllipse(BRect(left, top + 4, left + knob, top + 4 + knob));

		font_height height;
		GetFontHeight(&height);
		SetHighColor(disabled ? mix_color(background, text, 110) : text);
		DrawString(Label(), BPoint(kPillWidth + 10,
			floorf((Bounds().Height() + height.ascent - height.descent) / 2)));
	}
};


// A picture of a desktop, cropped to fill the view and kept small in memory.
class ThumbnailView : public BView {
public:
	ThumbnailView()
		:
		BView("thumbnail", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fPicture(NULL)
	{
		SetExplicitMinSize(BSize(200, 120));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 120));
		SetExplicitPreferredSize(BSize(330, 120));
	}

	virtual ~ThumbnailView()
	{
		delete fPicture;
	}

	void
	SetPath(const char* path)
	{
		delete fPicture;
		fPicture = NULL;
		BBitmap* original = BTranslationUtils::GetBitmap(path);
		if (original != NULL) {
			// the originals are as large as a screen: four of them would be a lot of memory
			BRect source = original->Bounds();
			float scale = std::min(1.0f, 480.0f / (source.Width() + 1));
			BRect size(0, 0, floorf(source.Width() * scale), floorf(source.Height() * scale));
			BBitmap* small = new BBitmap(size, B_BITMAP_ACCEPTS_VIEWS, B_RGB32);
			if (small->IsValid()) {
				BView drawing(size, "scale", B_FOLLOW_NONE, 0);
				small->AddChild(&drawing);
				small->Lock();
				drawing.DrawBitmap(original, source, size, B_FILTER_BITMAP_BILINEAR);
				drawing.Sync();
				small->Unlock();
				small->RemoveChild(&drawing);
				fPicture = small;
			} else
				delete small;
			delete original;
		}
		Invalidate();
	}

	virtual void
	Draw(BRect updateRect)
	{
		BRect bounds = Bounds();
		SetHighUIColor(B_PANEL_BACKGROUND_COLOR);
		FillRect(bounds);
		if (fPicture != NULL) {
			BRect source = fPicture->Bounds();
			float scale = std::max(bounds.Width() / source.Width(),
				bounds.Height() / source.Height());
			float width = bounds.Width() / scale;
			float height = bounds.Height() / scale;
			float left = source.left + (source.Width() - width) / 2;
			float top = source.top + (source.Height() - height) / 2;
			DrawBitmap(fPicture, BRect(left, top, left + width, top + height), bounds,
				B_FILTER_BITMAP_BILINEAR);
		}
		SetHighColor(
			mix_color(ui_color(B_PANEL_BACKGROUND_COLOR), ui_color(B_PANEL_TEXT_COLOR), 40));
		StrokeRect(bounds);
	}

private:
	BBitmap*	fPicture;
};


// One palette on the Appearance page: a round mark, a small swatch, the name and a line about it.
// A click chooses it; the chosen row has an accent outline.
class ThemeRow : public BView {
public:
	ThemeRow(const char* value, const char* title, const char* subtitle, rgb_color paper,
		rgb_color ink, rgb_color mark)
		:
		BView("theme", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fValue(value),
		fTitle(title),
		fSubtitle(subtitle),
		fPaper(paper),
		fInk(ink),
		fMark(mark),
		fSelected(false)
	{
		SetExplicitMinSize(BSize(300, 56));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 56));
		SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 56));
	}

	const BString&
	Value() const
	{
		return fValue;
	}

	void
	SetSelected(bool selected)
	{
		if (selected == fSelected)
			return;
		fSelected = selected;
		Invalidate();
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		SetLowColor(background);
		FillRect(Bounds(), B_SOLID_LOW);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

		BRect frame = Bounds().InsetByCopy(1, 2);
		SetHighColor(text.red, text.green, text.blue, fSelected ? 14 : 8);
		FillRoundRect(frame, 7, 7);
		SetPenSize(fSelected ? 1.5f : 1);
		SetHighColor(fSelected ? accent : mix_color(background, text, 50));
		StrokeRoundRect(frame, 7, 7);
		SetPenSize(1);

		float middle = (frame.top + frame.bottom) / 2;
		SetHighColor(fSelected ? accent : mix_color(background, text, 120));
		StrokeEllipse(BPoint(frame.left + 22, middle), 7, 7);
		if (fSelected)
			FillEllipse(BPoint(frame.left + 22, middle), 3.5f, 3.5f);

		BRect swatch(frame.left + 42, middle - 14, frame.left + 70, middle + 14);
		SetHighColor(fPaper);
		FillRoundRect(swatch, 6, 6);
		SetHighColor(fInk);
		FillEllipse(BPoint(swatch.left + 14, swatch.top + 14), 7, 7);
		SetHighColor(fMark);
		FillEllipse(BPoint(swatch.left + 18, swatch.top + 10), 4.5f, 4.5f);

		float textLeft = swatch.right + 14;
		BFont bold(be_bold_font);
		SetFont(&bold);
		SetHighColor(text);
		DrawString(fTitle.String(), BPoint(textLeft, middle - 2));
		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.9f);
		SetFont(&small);
		SetHighColor(mix_color(background, text, 150));
		DrawString(fSubtitle.String(), BPoint(textLeft, middle + 15));
	}

	virtual void
	MouseDown(BPoint where)
	{
		BMessage message(kMsgPalette);
		message.AddString("value", fValue.String());
		Window()->PostMessage(&message);
	}

private:
	BString fValue;
	BString fTitle;
	BString fSubtitle;
	rgb_color fPaper;
	rgb_color fInk;
	rgb_color fMark;
	bool fSelected;
};


static const int32 kThemeCount = 4;
static const int32 kLauncherKinds = 5;
static const int32 kPageCount = 8;
static const char* const kPageNames[kPageCount] = {"Appearance", "Layout", "Backgrounds",
	"Weather", "Launcher", "Screen saver", "Apps", "Reset"};
// what else a person may type to find a page
static const char* const kPageWords[kPageCount] = {"theme palette accent color font window",
	"dock top bar deskbar transparency", "wallpaper picture desktop image", "city place forecast",
	"search apps mail people files", "saver clock widgets idle", "install package fonts",
	"defaults stock remove uninstall"};


// As large as the design, but never larger than the screen.
static BRect
WindowFrame()
{
	BRect screen = BScreen().Frame();
	float width = std::min(940.0f, screen.Width() - 20);
	float height = std::min(640.0f, screen.Height() - 130);
	return BRect(screen.left + 10, screen.top + 30, screen.left + 10 + width - 1,
		screen.top + 30 + height - 1);
}


class SettingsWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "SettingsWindow")
	SettingsWindow()
		:
		BWindow(WindowFrame(), "Nocturne Settings", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
		fAppearance("appearance"),
		fLayout("layout"),
		fLauncher("launcher"),
		fSaver("screensaver"),
		fWallpaperPanel(NULL),
		fWallpaperDesktop(-1),
		fInstalling(false)
	{
		fAppearance.Load();
		fLayout.Load();
		fLauncher.Load();
		fSaver.Load();
		_Build();
	}

	virtual void
	MessageReceived(BMessage* m)
	{
		switch (m->what) {
		case kMsgPage: {
			int32 i = fPages->CurrentSelection();
			if (i >= 0)
				fCards->SetVisibleItem(i);
			break;
		}
		case kMsgSearch:
			_Search(fSearch->Text());
			break;
		case kMsgAppearanceDefaults:
			_AppearanceDefaults();
			break;
		case kMsgApplyAll:
			_ApplyAll();
			break;
		case kMsgShowPage: {
			// "NocturneSettings weather" opens on the Weather page
			const char* name;
			if (m->FindString("page", &name) != B_OK)
				break;
			for (int32 i = 0; i < fPages->CountItems(); i++) {
				BStringItem* item = static_cast<BStringItem*>(fPages->ItemAt(i));
				if (strcasecmp(item->Text(), name) == 0)
					fPages->Select(i);
			}
			Activate();
			break;
		}
		case kMsgWallpaperPick: {
			int32 desktop;
			const char* path;
			if (m->FindInt32("desktop", &desktop) == B_OK && m->FindString("path", &path) == B_OK)
				_SetWallpaper(desktop, path);
			break;
		}
		case kMsgWallpaperOther: {
			if (m->FindInt32("desktop", &fWallpaperDesktop) != B_OK)
				break;
			if (fWallpaperPanel == NULL) {
				fWallpaperPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this), NULL,
					B_FILE_NODE, false, new BMessage(kMsgWallpaperFile));
			}
			fWallpaperPanel->Show();
			break;
		}
		case kMsgWallpaperFile: {
			entry_ref ref;
			if (m->FindRef("refs", &ref) != B_OK || fWallpaperDesktop < 0
				|| fWallpaperDesktop >= kDesktops)
				break;
			BPath picture(&ref);
			BPopUpMenu* menu = fWallpaperMenus[fWallpaperDesktop];
			// the new item goes before the separator and "Other image"
			_AddPicture(menu, fWallpaperDesktop, picture, picture, menu->CountItems() - 2);
			_SetWallpaper(fWallpaperDesktop, picture.Path());
			break;
		}
		case kMsgWallpaperDefault: {
			Settings wallpaper("wallpaper");
			wallpaper.Load();
			for (int32 i = 0; i < kDesktops; i++) {
				BString key("desktop");
				key << i + 1;
				wallpaper.Set(key.String(), "");
			}
			wallpaper.Save();
			ApplyNocturneWallpaper(true);
			_RefreshBackgrounds();
			BPath choices[kDesktops];
			WallpaperChoices(choices);
			for (int32 i = 0; i < kDesktops; i++) {
				for (int32 j = 0; j < fWallpaperMenus[i]->CountItems(); j++) {
					BMenuItem* item = fWallpaperMenus[i]->ItemAt(j);
					BMessage* message = item->Message();
					const char* path;
					if (message != NULL && message->FindString("path", &path) == B_OK
						&& strcmp(path, choices[i].Path()) == 0)
						item->SetMarked(true);
				}
			}
			break;
		}
		case kMsgPalette: {
			const char* v;
			if (m->FindString("value", &v) == B_OK)
				_SetPalette(v);
			break;
		}
		case kMsgAccent: {
			int32 i;
			if (m->FindInt32("index", &i) == B_OK) {
				fAppearance.Set("accent", kAccentNames[i]);
				fAppearance.Save();
				_ApplyColors();
			}
			break;
		}
		case kMsgFontSet: {
			int32 i;
			if (m->FindInt32("index", &i) != B_OK)
				break;
			float size = static_cast<float>(fAppearance.GetInt("fontsize", 12));
			if (Nocturne::ApplyFontSet(i, size)) {
				fAppearance.SetInt("fontset", i);
				fAppearance.Save();
				fFontNote->SetText("Applied. Running apps pick up the new fonts when reopened.");
			} else {
				fFontNote->SetText(
					BString("Not installed yet. Install it from the Apps page: pkgman install ")
					<< Nocturne::kFontSets[i].package);
			}
			break;
		}
		case kMsgNocturneLook: {
			bool on = fLookBox->Value() == B_CONTROL_ON;
			ApplyNocturneLook(on);
			fAppearance.Set("look", on ? "nocturne" : "stock");
			fAppearance.Save();
			break;
		}
		case kMsgLayout: {
			const char* v;
			if (m->FindString("value", &v) == B_OK) {
				fLayout.Set("mode", v);
				fLayout.Save();
				ApplyNocturneLayout(strcmp(v, "dock") == 0);
			}
			break;
		}
		case kMsgTopBarTransparency: {
			Settings topBar("topbar");
			topBar.Load();
			topBar.SetInt("transparency", fTopBarTransparency->Value());
			topBar.Save();
			break;
		}
		case kMsgDockTransparency: {
			Settings dock("dock");
			dock.Load();
			dock.SetInt("transparency", fDockTransparency->Value());
			dock.Save();
			break;
		}
		case kMsgDockSize:
		case kMsgDockHide: {
			// the dock keeps its pinned items in the same file, so it is read again first
			Settings dock("dock");
			dock.Load();
			const char* v;
			if (m->what == kMsgDockSize && m->FindString("value", &v) == B_OK)
				dock.Set("size", v);
			else if (m->what == kMsgDockHide) {
				dock.SetBool("autohide", fDockHide->Value() == B_CONTROL_ON);
				dock.SetBool("coverhide", fDockCover->Value() == B_CONTROL_ON);
			}
			dock.Save();
			break;
		}
		case kMsgWeatherToggle: {
			Settings weather("weather");
			weather.Load();
			weather.SetBool("enabled", fWeatherEnabled->Value() == B_CONTROL_ON);
			weather.SetBool("saver", fWeatherSaver->Value() == B_CONTROL_ON);
			weather.Save();
			Settings bar("topbar");
			bar.Load();
			bar.SetBool("showweather", fWeatherBar->Value() == B_CONTROL_ON);
			bar.Save();
			_ShowWeatherStatus();
			if (fWeatherEnabled->Value() == B_CONTROL_ON)
				_FetchWeather(false);
			break;
		}
		case kMsgWeatherFind: {
			// the place picker, or the place saved by an earlier version
			Settings weather("weather");
			weather.Load();
			PlacePicker* picker = new PlacePicker(BMessenger(this),
				weather.Get("city", "").String(), weather.Get("state", "").String(),
				weather.Get("country_code", weather.Get("country", "").String()).String());
			picker->Show();
			break;
		}
		case kMsgPlaceChosen: {
			Settings weather("weather");
			weather.Load();
			weather.Set("city", m->GetString("city", ""));
			weather.Set("state", m->GetString("state", ""));
			weather.Set("country", m->GetString("country", ""));
			weather.Set("country_code", m->GetString("country_code", ""));
			weather.SetBool("enabled", true);
			weather.Save();
			fWeatherEnabled->SetValue(B_CONTROL_ON);
			_ShowPlace();
			fWeatherStatus->SetText("Asking the weather service" B_UTF8_ELLIPSIS);
			_FetchWeather(true);
			break;
		}
		case kMsgWeatherRefresh:
			fWeatherStatus->SetText("Asking the weather service" B_UTF8_ELLIPSIS);
			_FetchWeather(true);
			break;
		case kMsgWeatherOption: {
			const char* key;
			const char* value;
			if (m->FindString("key", &key) == B_OK && m->FindString("value", &value) == B_OK) {
				Settings weather("weather");
				weather.Load();
				weather.Set(key, value);
				weather.Save();
				_ShowWeatherStatus();
			}
			break;
		}
		case kMsgWeatherDone: {
			const char* error;
			if (m->FindString("error", &error) == B_OK && error[0] != '\0')
				fWeatherStatus->SetText(error);
			else
				_ShowWeatherStatus();
			break;
		}
		case kMsgSaverTest: {
			_SaveComponentPages();
			SaverTestWindow* window = SaverTestWindow::Create();
			if (window == NULL) {
				BAlert* alert = new BAlert("Screen saver",
					"The Nocturne screen saver is not installed.", "OK");
				alert->Go(NULL);
				break;
			}
			window->Show();
			break;
		}
		case kMsgLauncher:
			_SaveComponentPages();
			break;
		case kMsgSaver:
		case kMsgSaverInterval:
		case kMsgOwner:
			_SaveComponentPages();
			// the saver only shows when Haiku's own screen saver is on
			if (EnableHaikuScreenSaver("Nocturne"))
				Nocturne::Log::Info("the screen saver was off: turned on in Haiku's preferences");
			break;
		case kMsgInstall: {
			const char* packages;
			if (fInstalling || m->FindString("packages", &packages) != B_OK)
				break;
			InstallJob* job = new InstallJob;
			job->target = BMessenger(this);
			job->packages = packages;
			thread_id thread = spawn_thread(InstallPackages, "install", B_NORMAL_PRIORITY, job);
			if (thread < 0) {
				delete job;
				fInstallStatus->SetText("Could not start the installation.");
				break;
			}
			fInstalling = true;
			_UpdateInstallRows();
			fInstallBar->SetTo(0);
			fInstallStatus->SetText("Starting...");
			resume_thread(thread);
			break;
		}
		case kMsgInstallProgress: {
			const char* text;
			if (m->FindString("text", &text) == B_OK)
				fInstallStatus->SetText(text);
			float percent;
			if (m->FindFloat("percent", &percent) == B_OK)
				fInstallBar->SetTo(percent);
			break;
		}
		case kMsgInstallDone: {
			int32 status = m->GetInt32("status", -1);
			fInstalling = false;
			_UpdateInstallRows();
			if (status == 0) {
				fInstallBar->SetTo(100);
				fInstallStatus->SetText("Done.");
			} else {
				BString text("Failed");
				const char* last = m->GetString("text", "");
				if (last[0] != '\0')
					text << ": " << last;
				fInstallStatus->SetText(text.String());
			}
			break;
		}
		case kMsgResetDefaults:
			_Reset(false);
			break;
		case kMsgResetStock:
			_Reset(true);
			break;
		case kMsgRemove:
			_Remove();
			break;
		default:
			BWindow::MessageReceived(m);
		}
	}

private:
	BRadioButton*
	_Radio(const char* label, uint32 what, const char* value, bool on)
	{
		BMessage* m = new BMessage(what);
		m->AddString("value", value);
		BRadioButton* r = new BRadioButton(label, m);
		r->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
		return r;
	}

	BCheckBox*
	_Check(const char* label, uint32 what, bool on)
	{
		BCheckBox* c = new ToggleSwitch(label, new BMessage(what));
		c->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
		return c;
	}

	BStringView*
	_Title(const char* title, const char* sub)
	{
		BStringView* t = new BStringView(NULL, title);
		BFont f(be_bold_font);
		f.SetSize(f.Size() * 1.6f);
		t->SetFont(&f);
		(void)sub;
		return t;
	}

	void
	_SetPalette(const char* value)
	{
		fAppearance.Set("palette", value);
		fAppearance.Save();
		_UpdateProfile();
		if (strcmp(value, "stock") == 0) {
			Nocturne::ApplyStockColors();
			ApplyNocturneLook(false);
			fLookBox->SetValue(B_CONTROL_OFF);
		} else
			_ApplyColors();
	}

	void
	_ApplyColors()
	{
		BString palette = fAppearance.Get("palette", "dark");
		if (palette == "stock")
			return;
		ApplyPalette(KindFromName(palette.String()),
			AccentIndexFor(fAppearance.Get("accent", "Amber").String()));
	}

	void
	_SaveComponentPages()
	{
		static const char* kLauncherGroups[] = {"apps", "mail", "people", "files", "actions"};
		for (int32 i = 0; i < kLauncherKinds; i++)
			fLauncher.SetBool(kLauncherGroups[i], fLauncherChecks[i]->Value() == B_CONTROL_ON);
		fLauncher.SetBool("footer", fLauncherFooter->Value() == B_CONTROL_ON);
		fLauncher.SetBool("folders", fLauncherFolders->Value() == B_CONTROL_ON);
		fLauncher.Save();

		static const char* kGroups[] = {"night_sky", "lighthouses", "winter_forest", "rain", "forest"};
		for (int32 i = 0; i < 5; i++)
			fSaver.SetBool(kGroups[i], fSaverGroups[i]->Value() == B_CONTROL_ON);
		fSaver.SetInt("seconds", fInterval->Value());
		fSaver.SetBool("fade", fFade->Value() == B_CONTROL_ON);
		static const char* kWidgets[] = {
			"clock", "moon", "now_playing", "battery", "haiku", "updates", "away_since", "credit"};
		for (int32 i = 0; i < 8; i++)
			fSaver.SetBool(kWidgets[i], fWidgets[i]->Value() == B_CONTROL_ON);
		fSaver.Set("owner_message", fOwner->Text());
		fSaver.Save();
	}

	void
	_Reset(bool stock)
	{
		if (stock) {
			Nocturne::ApplyStockColors();
			ApplyNocturneLook(false);
			Nocturne::ApplyFontSet(3, 12);
			ApplyNocturneWallpaper(false);
			ApplyNocturneLayout(false);
			QuitApp(kLauncherSignature);
			RunNocturneTool("nocturne_icons", "--restore");
			RunNocturneTool("nocturne_sysicons", "--restore");
			fAppearance.Set("palette", "stock");
			fAppearance.Set("look", "stock");
			fAppearance.Set("fontset", "3");
			fLayout.Set("mode", "deskbar");
		} else {
			fAppearance.Set("palette", "dark");
			fAppearance.Set("accent", "Amber");
			fAppearance.Set("look", "nocturne");
			fAppearance.Set("fontset", "0");
			fLayout.Set("mode", "dock");
			_ApplyColors();
			ApplyNocturneLook(true);
			Nocturne::ApplyFontSet(0, 12);
			ApplyNocturneWallpaper(true);
			ApplyNocturneLayout(true);
			StartLauncher();
			RunNocturneTool("nocturne_icons");
			RunNocturneTool("nocturne_sysicons");
		}
		fAppearance.Save();
		fLayout.Save();
		_UpdateProfile();
		BAlert* a = new BAlert("Reset",
			stock ? "Haiku is back to its stock look. Apps that are already open "
					"change when you reopen them."
				  : "Nocturne defaults are back: dark palette, amber accent, Inter "
					"fonts and the dock. Reopen apps to see the controls.",
			"OK");
		a->Go(NULL);
	}

	// Takes Nocturne off the machine. The script restores stock Haiku, deletes the files and the
	// package, and quits this app, so it runs in a Terminal of its own: the person sees what it
	// does, and it does not depend on this app staying alive.
	void
	_Remove()
	{
		BAlert* alert = new BAlert("Remove",
			"Remove Nocturne completely?\n\nHaiku goes back to its stock look, and everything "
			"Nocturne installed is deleted, including its settings and the package. Nocturne "
			"Settings closes.",
			"Cancel", "Remove Nocturne", NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->SetShortcut(0, B_ESCAPE);
		if (alert->Go() != 1)
			return;
		BPath script;
		FindNocturneFile("bin/nocturne_uninstall", script);
		BString command("Terminal -t 'Remove Nocturne' sh -c \"'");
		command << script.Path() << "'; echo; echo 'Press Return to close this window.'; "
			"read answer\" >/dev/null 2>&1 &";
		if (system(command.String()) != 0)
			RunNocturneTool("nocturne_uninstall", ">/dev/null 2>&1 &");
	}

	void
	_Build()
	{
		fPages = new BListView();
		for (int32 i = 0; i < kPageCount; i++)
			fPages->AddItem(new PageItem(kPageNames[i], i));
		fPages->SetSelectionMessage(new BMessage(kMsgPage));
		fPages->Select(0);
		BScrollView* pages = new BScrollView("pages", fPages, 0, false, false, B_NO_BORDER);
		pages->SetExplicitMinSize(BSize(210, B_SIZE_UNSET));
		pages->SetExplicitMaxSize(BSize(210, B_SIZE_UNLIMITED));

		BView* cards = new BView("cards", 0);
		fCards = new BCardLayout();
		cards->SetLayout(fCards);
		fCards->AddView(_AppearancePage());
		fCards->AddView(_LayoutPage());
		fCards->AddView(_BackgroundsPage());
		fCards->AddView(_WeatherPage());
		fCards->AddView(_LauncherPage());
		fCards->AddView(_SaverPage());
		fCards->AddView(_AppsPage());
		fCards->AddView(_ResetPage());

		BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
			.SetInsets(0)
			.Add(_Header())
			.Add(new BSeparatorView(B_HORIZONTAL))
			.AddGroup(B_HORIZONTAL, 0, 1.0f)
				.Add(pages)
				.Add(new BSeparatorView(B_VERTICAL))
				.Add(cards, 3.0f)
				.End()
			.End();
		_UpdateProfile();
	}

	// The bar on top: the name of the app, the active profile, and a box that finds a page.
	BView*
	_Header()
	{
		BGroupView* header = new BGroupView(B_HORIZONTAL, 12);
		header->GroupLayout()->SetInsets(16, 10, 16, 10);

		app_info info;
		be_app->GetAppInfo(&info);
		header->AddChild(new IconView(info.ref, 32));

		BStringView* title = new BStringView(NULL, "Nocturne Desktop");
		BFont bold(be_bold_font);
		bold.SetSize(bold.Size() * 1.1f);
		title->SetFont(&bold);
		BStringView* subtitle = new BStringView(NULL, "System Preferences");
		BFont small(be_plain_font);
		small.SetSize(small.Size() * 0.9f);
		subtitle->SetFont(&small);
		BGroupView* names = new BGroupView(B_VERTICAL, 0);
		names->GroupLayout()->SetInsets(0);
		names->AddChild(title);
		names->AddChild(subtitle);
		header->AddChild(names);
		header->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());

		fProfile = new BStringView(NULL, "");
		header->AddChild(fProfile);
		header->AddChild(new BSeparatorView(B_VERTICAL));
		// every change is written as soon as it is made
		header->AddChild(new BStringView(NULL, "Settings Saved"));
		header->AddChild(new BSeparatorView(B_VERTICAL));

		fSearch = new BTextControl("search", "Search:", "", NULL);
		fSearch->SetModificationMessage(new BMessage(kMsgSearch));
		fSearch->SetExplicitMaxSize(BSize(240, B_SIZE_UNSET));
		header->AddChild(fSearch);
		return header;
	}

	void
	_UpdateProfile()
	{
		BString palette = fAppearance.Get("palette", "dark");
		BString text("Active Profile: ");
		if (palette == "stock")
			text << "Haiku";
		else if (palette == "sepia")
			text << "Nocturne Sepia";
		else if (palette == "dracula")
			text << "Nocturne Dracula";
		else
			text << "Nocturne Dark";
		fProfile->SetText(text.String());
		for (int32 i = 0; i < kThemeCount; i++)
			fThemeRows[i]->SetSelected(fThemeRows[i]->Value() == palette);
	}

	// Chooses the first page whose name or one of its words has the typed text in it.
	void
	_Search(const char* text)
	{
		BString wanted(text);
		wanted.Trim();
		if (wanted.Length() == 0)
			return;
		for (int32 i = 0; i < kPageCount; i++) {
			BString words(kPageNames[i]);
			words << " " << kPageWords[i];
			if (words.IFindFirst(wanted) >= 0) {
				fPages->Select(i);
				return;
			}
		}
	}

	BView*
	_Page(BGroupLayout*& g)
	{
		BView* v = new BView("page", 0);
		g = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
		v->SetLayout(g);
		g->SetInsets(B_USE_BIG_INSETS);
		return v;
	}

	// A row of settings: a name with a line under it at the left, the control at the right.
	BBox*
	_SettingRow(const char* title, const char* subtitle, BView* control)
	{
		BBox* box = new BBox("row");
		BGroupLayout* layout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
		layout->SetInsets(14, 10, 14, 10);
		box->SetLayout(layout);

		BGroupLayout* names = new BGroupLayout(B_VERTICAL, 0);
		BView* namesView = new BView("names", 0);
		namesView->SetLayout(names);
		names->SetInsets(0);
		BStringView* name = new BStringView(NULL, title);
		BFont bold(be_bold_font);
		name->SetFont(&bold);
		names->AddView(name);
		if (subtitle != NULL) {
			BStringView* line = new BStringView(NULL, subtitle);
			BFont small(be_plain_font);
			small.SetSize(small.Size() * 0.9f);
			line->SetFont(&small);
			line->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
			names->AddView(line);
		}
		layout->AddView(namesView);
		layout->AddItem(BSpaceLayoutItem::CreateGlue());
		layout->AddView(control);
		return box;
	}

	// A card with a bold heading; "layout" takes its rows.
	BBox*
	_Card(const char* title, BGroupLayout*& layout)
	{
		BBox* box = _Panel(layout);
		layout->SetInsets(14, 10, 14, 12);
		layout->SetSpacing(6);
		BStringView* name = new BStringView(NULL, title);
		BFont bold(be_bold_font);
		name->SetFont(&bold);
		name->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		layout->AddView(name);
		return box;
	}

	BView*
	_AppearancePage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Appearance", NULL));
		g->AddView(new BStringView(
			NULL, "How windows and controls look, the palette, the accent color and fonts."));

		BGroupLayout* themes;
		BBox* themesBox = _Panel(themes);
		themes->SetInsets(14, 10, 14, 12);
		themes->SetSpacing(6);
		BStringView* themesTitle = new BStringView(NULL, "Themes");
		BFont bold(be_bold_font);
		themesTitle->SetFont(&bold);
		themes->AddView(themesTitle);
		fThemeRows[0] = new ThemeRow("dark", "Nocturne Dark: night colors, light text",
			"Deep charcoal interfaces with warm amber highlights.", make_color(28, 31, 38),
			make_color(60, 66, 80), make_color(233, 179, 60));
		fThemeRows[1] = new ThemeRow("sepia", "Nocturne Sepia: warm paper, brown ink",
			"Cream paper tones with dark brown text.", make_color(238, 226, 200),
			make_color(205, 184, 148), make_color(130, 84, 40));
		fThemeRows[2] = new ThemeRow("dracula",
			"Nocturne Dracula: a lighter night, purple and pink", "A softer dark with purple and pink accents.", make_color(40, 42, 54),
			make_color(68, 71, 90), make_color(189, 147, 249));
		fThemeRows[3] = new ThemeRow("stock", "Haiku: the stock look",
			"Haiku's own colors, windows and fonts.", make_color(216, 216, 216),
			make_color(170, 170, 170), make_color(51, 102, 152));
		for (int32 i = 0; i < kThemeCount; i++)
			themes->AddView(fThemeRows[i]);
		g->AddView(themesBox);

		fAccentMenu = new BPopUpMenu("accent");
		int32 cur = AccentIndexFor(fAppearance.Get("accent", "Amber").String());
		for (int32 i = 0; i < 7; i++) {
			BMessage* m = new BMessage(kMsgAccent);
			m->AddInt32("index", i);
			BMenuItem* item = new BMenuItem(kAccentNames[i], m);
			item->SetMarked(i == cur);
			fAccentMenu->AddItem(item);
		}
		g->AddView(_SettingRow("Accent color", NULL, new BMenuField("accent", NULL, fAccentMenu)));

		fLookBox = _Check("", kMsgNocturneLook, fAppearance.Get("look", "nocturne") == "nocturne");
		g->AddView(_SettingRow("Window Style & Controls",
			"Use Nocturne window tabs and flat controls (reopen apps to see the controls)",
			fLookBox));

		fFontMenu = new BPopUpMenu("fonts");
		int32 fcur = fAppearance.GetInt("fontset", 0);
		for (int32 i = 0; i < Nocturne::kFontSetCount; i++) {
			BMessage* m = new BMessage(kMsgFontSet);
			m->AddInt32("index", i);
			BString label(Nocturne::kFontSets[i].name);
			if (!Nocturne::FontSetAvailable(Nocturne::kFontSets[i]))
				label << " (not installed)";
			BMenuItem* item = new BMenuItem(label.String(), m);
			item->SetMarked(i == fcur);
			fFontMenu->AddItem(item);
		}
		fFontNote = new BStringView(NULL, "");
		g->AddView(_SettingRow("Font set", NULL, new BMenuField("fonts", NULL, fFontMenu)));
		g->AddView(fFontNote);
		g->AddItem(BSpaceLayoutItem::CreateGlue());

		// the buttons stay on the left, as on every Nocturne page
		BGroupView* footer = new BGroupView(B_HORIZONTAL, 8);
		footer->GroupLayout()->SetInsets(0);
		BButton* apply = new BButton("Apply to All", new BMessage(kMsgApplyAll));
		apply->MakeDefault(true);
		footer->AddChild(apply);
		footer->AddChild(new BButton("Defaults", new BMessage(kMsgAppearanceDefaults)));
		footer->AddChild(new BStringView(NULL, "Changes apply immediately to Nocturne apps."));
		footer->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		g->AddView(footer);
		return v;
	}

	// The palette, accent, window style and font set back to the Nocturne defaults.
	void
	_AppearanceDefaults()
	{
		fAppearance.Set("palette", "dark");
		fAppearance.Set("accent", "Amber");
		fAppearance.Set("look", "nocturne");
		fAppearance.Set("fontset", "0");
		fAppearance.Save();
		_ApplyColors();
		ApplyNocturneLook(true);
		Nocturne::ApplyFontSet(0, 12);
		fLookBox->SetValue(B_CONTROL_ON);
		fAccentMenu->ItemAt(AccentIndexFor("Amber"))->SetMarked(true);
		fFontMenu->ItemAt(0)->SetMarked(true);
		_UpdateProfile();
		fFontNote->SetText("Back to the Nocturne defaults.");
	}

	// Applies what is chosen once more, for apps that were opened before the choice.
	void
	_ApplyAll()
	{
		_ApplyColors();
		ApplyNocturneLook(fAppearance.Get("look", "nocturne") == "nocturne");
		int32 fontSet = fAppearance.GetInt("fontset", 0);
		float size = static_cast<float>(fAppearance.GetInt("fontsize", 12));
		if (Nocturne::ApplyFontSet(fontSet, size))
			fFontNote->SetText("Applied. Running apps pick up the choices when reopened.");
	}

	BView*
	_LayoutPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Layout", NULL));
		g->AddView(
			new BStringView(NULL, "Where the app list, the clock and the status icons live."));

		BGroupLayout* desktop;
		BBox* desktopCard = _Card("Desktop", desktop);
		BString mode = fLayout.Get("mode", "dock");
		desktop->AddView(
			_Radio("Top bar and dock, with a start button", kMsgLayout, "dock", mode == "dock"));
		desktop->AddView(_Radio("Deskbar: Haiku's own, in the top-right corner", kMsgLayout,
			"deskbar", mode == "deskbar"));
		desktop->AddView(new BStringView(
			NULL, "Switching starts or quits the Nocturne dock and the Deskbar right away."));
		g->AddView(desktopCard);

		BGroupLayout* dockLayout;
		BBox* dockCard = _Card("Dock", dockLayout);
		Settings dock("dock");
		dock.Load();
		BString size = dock.Get("size", "small");
		// "tiny" is what small used to be called
		if (size == "tiny")
			size = "small";
		BPopUpMenu* sizes = new BPopUpMenu("sizes");
		static const char* const kSizeNames[] = {"mini", "small", "medium", "large"};
		static const char* const kSizeLabels[] = {"Mini", "Small", "Medium", "Large"};
		for (int32 i = 0; i < 4; i++) {
			BMessage* m = new BMessage(kMsgDockSize);
			m->AddString("value", kSizeNames[i]);
			BMenuItem* item = new BMenuItem(kSizeLabels[i], m);
			item->SetMarked(size == kSizeNames[i]);
			sizes->AddItem(item);
		}
		dockLayout->AddView(new BMenuField("Dock size:", sizes));
		fDockHide = _Check("Hide the dock until the mouse reaches the bottom edge", kMsgDockHide,
			dock.GetBool("autohide", false));
		dockLayout->AddView(fDockHide);
		fDockCover = _Check("Hide the dock while a window covers it", kMsgDockHide,
			dock.GetBool("coverhide", true));
		dockLayout->AddView(fDockCover);
		dockLayout->AddView(new BStringView(NULL, "Right-click the dock for the same options."));
		g->AddView(dockCard);

		BGroupLayout* transparency;
		BBox* transparencyCard = _Card("Transparency", transparency);
		Settings topBar("topbar");
		topBar.Load();
		fTopBarTransparency = new BSlider("topbartransparency", "Top bar transparency",
			new BMessage(kMsgTopBarTransparency), 0, 100, B_HORIZONTAL);
		fTopBarTransparency->SetValue(topBar.GetInt("transparency", 100));
		fTopBarTransparency->SetHashMarks(B_HASH_MARKS_BOTTOM);
		fTopBarTransparency->SetHashMarkCount(5);
		fTopBarTransparency->SetLimitLabels("Solid", "Clear");
		fTopBarTransparency->SetTarget(this);
		transparency->AddView(fTopBarTransparency);
		fDockTransparency = new BSlider("transparency", "Dock transparency",
			new BMessage(kMsgDockTransparency), 0, 80, B_HORIZONTAL);
		fDockTransparency->SetValue(dock.GetInt("transparency", 60));
		fDockTransparency->SetHashMarks(B_HASH_MARKS_BOTTOM);
		fDockTransparency->SetHashMarkCount(5);
		fDockTransparency->SetLimitLabels("Solid", "80%");
		fDockTransparency->SetTarget(this);
		transparency->AddView(fDockTransparency);
		g->AddView(transparencyCard);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	// A picture for each desktop (workspace), from the Nocturne folder or any image.
	BView*
	_BackgroundsPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Backgrounds", NULL));
		g->AddView(new BStringView(NULL, "A picture for each desktop. A change shows at once."));

		BPath choices[kDesktops];
		WallpaperChoices(choices);
		std::vector<BPath> pictures;
		ListWallpapers(pictures);

		BView* grid = new BView("desktops", 0);
		BGridLayout* gridLayout = new BGridLayout(B_USE_BIG_SPACING, B_USE_BIG_SPACING);
		gridLayout->SetInsets(0);
		grid->SetLayout(gridLayout);
		for (int32 i = 0; i < kDesktops; i++) {
			BPopUpMenu* menu = new BPopUpMenu("pictures");
			bool marked = false;
			for (size_t j = 0; j < pictures.size(); j++)
				marked |= _AddPicture(menu, i, pictures[j], choices[i]);
			if (!marked)
				_AddPicture(menu, i, choices[i], choices[i]);
			menu->AddSeparatorItem();
			BMessage* other = new BMessage(kMsgWallpaperOther);
			other->AddInt32("desktop", i);
			menu->AddItem(new BMenuItem("Other image" B_UTF8_ELLIPSIS, other));
			fWallpaperMenus[i] = menu;

			BGroupLayout* card;
			BBox* cardBox = _Panel(card);
			card->SetInsets(12, 10, 12, 12);
			card->SetSpacing(8);
			fWallpaperTitles[i] = new BStringView(NULL, "");
			BFont bold(be_bold_font);
			fWallpaperTitles[i]->SetFont(&bold);
			card->AddView(fWallpaperTitles[i]);
			fWallpaperThumbs[i] = new ThumbnailView();
			card->AddView(fWallpaperThumbs[i]);

			BGroupView* pick = new BGroupView(B_HORIZONTAL, 8);
			pick->GroupLayout()->SetInsets(0);
			pick->AddChild(new BMenuField("pick", NULL, menu));
			pick->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
			BString tag("Desktop ");
			tag << i + 1;
			BStringView* tagView = new BStringView(NULL, tag.String());
			tagView->SetHighUIColor(B_CONTROL_HIGHLIGHT_COLOR);
			pick->AddChild(tagView);
			card->AddView(pick);
			gridLayout->AddView(cardBox, i % 2, i / 2);
		}
		g->AddView(grid);
		_RefreshBackgrounds();

		// the buttons stay on the left, as on every Nocturne page
		BGroupView* buttons = new BGroupView(B_HORIZONTAL, 8);
		buttons->GroupLayout()->SetInsets(0);
		BButton* defaults = new BButton("Use the four Nocturne desktops",
			new BMessage(kMsgWallpaperDefault));
		defaults->MakeDefault(true);
		buttons->AddChild(defaults);
		BMessage* browse = new BMessage(kMsgWallpaperOther);
		browse->AddInt32("desktop", std::min(current_workspace(), kDesktops - 1));
		buttons->AddChild(new BButton("Browse custom backgrounds" B_UTF8_ELLIPSIS, browse));
		buttons->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		g->AddView(buttons);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	// The pictures and names on the desktop cards, from the settings.
	void
	_RefreshBackgrounds()
	{
		BPath choices[kDesktops];
		WallpaperChoices(choices);
		for (int32 i = 0; i < kDesktops; i++) {
			BString name = choices[i].Leaf();
			int32 dot = name.FindLast('.');
			if (dot > 0)
				name.Truncate(dot);
			int32 dash = name.FindLast(" - ");
			if (dash >= 0)
				name.Remove(0, dash + 3);
			BString title("Desktop ");
			title << i + 1 << " \xe2\x80\x94 " << name;
			fWallpaperTitles[i]->SetText(title.String());
			fWallpaperThumbs[i]->SetPath(choices[i].Path());
		}
	}

	// Adds a picture to a desktop's menu, marked when it is the desktop's current one.
	bool
	_AddPicture(BPopUpMenu* menu, int32 desktop, const BPath& picture, const BPath& current,
		int32 at = -1)
	{
		BString label = picture.Leaf();
		int32 dot = label.FindLast('.');
		if (dot > 0)
			label.Truncate(dot);
		BMessage* message = new BMessage(kMsgWallpaperPick);
		message->AddInt32("desktop", desktop);
		message->AddString("path", picture.Path());
		BMenuItem* item = new BMenuItem(label.String(), message);
		bool isCurrent = strcmp(picture.Path(), current.Path()) == 0;
		item->SetMarked(isCurrent);
		menu->AddItem(item, at < 0 ? menu->CountItems() : at);
		return isCurrent;
	}

	void
	_SetWallpaper(int32 desktop, const char* path)
	{
		Settings wallpaper("wallpaper");
		wallpaper.Load();
		BString key("desktop");
		key << desktop + 1;
		wallpaper.Set(key.String(), path);
		wallpaper.Save();
		ApplyNocturneWallpaper(true);
		_RefreshBackgrounds();
	}

	// A pop-up menu that saves its choice under a key of the weather settings.
	BMenuField*
	_WeatherChoice(const char* label, const char* key, const char* const* values,
		const char* const* labels, int32 count, const char* fallback)
	{
		Settings weather("weather");
		weather.Load();
		BString current = weather.Get(key, fallback);
		BPopUpMenu* menu = new BPopUpMenu(label);
		for (int32 i = 0; i < count; i++) {
			BMessage* message = new BMessage(kMsgWeatherOption);
			message->AddString("key", key);
			message->AddString("value", values[i]);
			BMenuItem* item = new BMenuItem(labels[i], message);
			item->SetMarked(current == values[i]);
			menu->AddItem(item);
		}
		return new BMenuField(label, menu);
	}

	BView*
	_WeatherPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Weather", NULL));
		g->AddView(new BStringView(NULL,
			"The weather shows in the top bar, and the screen saver and lock screen follow it."));

		Settings weather("weather");
		weather.Load();
		Settings bar("topbar");
		bar.Load();
		BGroupLayout* place;
		BBox* placeCard = _Card("Place", place);
		fWeatherEnabled = _Check("Use the weather", kMsgWeatherToggle,
			weather.GetBool("enabled", false));
		fWeatherEnabled->SetTarget(this);
		place->AddView(fWeatherEnabled);

		BView* placeRow = new BView("place", 0);
		BGroupLayout* placeRowLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
		placeRowLayout->SetInsets(0);
		placeRow->SetLayout(placeRowLayout);
		fPlaceFlag = new FlagView();
		placeRowLayout->AddView(fPlaceFlag);
		fPlaceLabel = new BStringView(NULL, "");
		BFont bold(be_bold_font);
		fPlaceLabel->SetFont(&bold);
		fPlaceLabel->SetAlignment(B_ALIGN_LEFT);
		fPlaceLabel->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		placeRowLayout->AddView(fPlaceLabel, 1.0f);
		BButton* choose = new BButton("Choose place" B_UTF8_ELLIPSIS, new BMessage(kMsgWeatherFind));
		choose->SetTarget(this);
		placeRowLayout->AddView(choose);
		place->AddView(placeRow);
		fWeatherStatus = new BStringView(NULL, "");
		place->AddView(fWeatherStatus);
		fWeatherScene = new BStringView(NULL, "");
		place->AddView(fWeatherScene);
		place->AddItem(BSpaceLayoutItem::CreateGlue());

		BGroupLayout* top;
		BBox* topCard = _Card("Top bar", top);
		static const char* const kUnitValues[] = {"c", "f"};
		static const char* const kUnitLabels[] = {"Celsius", "Fahrenheit"};
		top->AddView(_WeatherChoice("Temperature:", "units", kUnitValues, kUnitLabels, 2, "c"));
		static const char* const kRefreshValues[] = {"5", "10", "15", "30", "60"};
		static const char* const kRefreshLabels[] = {
			"Every 5 minutes", "Every 10 minutes", "Every 15 minutes", "Every 30 minutes",
			"Every hour"};
		top->AddView(_WeatherChoice("Update:", "refresh", kRefreshValues, kRefreshLabels, 5, "15"));
		fWeatherBar = _Check("Show the weather in the top bar", kMsgWeatherToggle,
			bar.GetBool("showweather", true));
		fWeatherBar->SetTarget(this);
		top->AddView(fWeatherBar);
		BButton* refresh = new BButton("Update now", new BMessage(kMsgWeatherRefresh));
		refresh->SetTarget(this);
		BView* refreshRow = new BView("refresh", 0);
		BGroupLayout* refreshLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
		refreshLayout->SetInsets(0);
		refreshRow->SetLayout(refreshLayout);
		refreshLayout->AddView(refresh);
		refreshLayout->AddItem(BSpaceLayoutItem::CreateGlue());
		top->AddView(refreshRow);
		top->AddItem(BSpaceLayoutItem::CreateGlue());

		BView* upper = new BView("upper", 0);
		BGroupLayout* upperLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
		upperLayout->SetInsets(0);
		upper->SetLayout(upperLayout);
		upperLayout->AddView(placeCard);
		upperLayout->AddView(topCard);
		g->AddView(upper);

		BGroupLayout* saver;
		BBox* saverCard = _Card("Screen saver and lock screen", saver);
		fWeatherSaver = _Check("Change the screen saver and lock screen with the weather",
			kMsgWeatherToggle, weather.GetBool("saver", true));
		fWeatherSaver->SetTarget(this);
		saver->AddView(fWeatherSaver);
		static const char* const kSceneValues[] = {
			"rain", "night_sky", "lighthouses", "forest", "winter_forest"};
		static const struct {
			const char* key;
			const char* label;
			const char* fallback;
		} kSlots[] = {{"scene_day_rain", "Day, rain or storm:", "lighthouses"},
			{"scene_night_rain", "Night, rain or storm:", "rain"},
			{"scene_day_dry", "Day, no rain:", "forest"},
			{"scene_night_dry", "Night, no rain:", "night_sky"},
			{"scene_day_snow", "Day, snow:", "winter_forest"},
			{"scene_night_snow", "Night, snow:", "winter_forest"}};
		// day on the left, night on the right
		BView* scenes = new BView("scenes", 0);
		BGridLayout* grid = new BGridLayout(B_USE_BIG_SPACING, B_USE_HALF_ITEM_SPACING);
		grid->SetInsets(0);
		scenes->SetLayout(grid);
		for (int32 i = 0; i < 6; i++) {
			BMenuField* field = _WeatherChoice(kSlots[i].label, kSlots[i].key, kSceneValues,
				Nocturne::kSceneLabels, Nocturne::kSceneCount, kSlots[i].fallback);
			grid->AddItem(field->CreateLabelLayoutItem(), (i % 2) * 2, i / 2);
			grid->AddItem(field->CreateMenuBarLayoutItem(), (i % 2) * 2 + 1, i / 2);
		}
		saver->AddView(scenes);
		static const char* const kForceValues[] = {
			"auto", "rain", "night_sky", "lighthouses", "forest", "winter_forest"};
		static const char* const kForceLabels[] = {
			"Follow the weather", "Rain", "Night sky", "Lighthouses", "Forest", "Winter forest"};
		saver->AddView(_WeatherChoice("Always show:", "force", kForceValues, kForceLabels, 6, "auto"));
		g->AddView(saverCard);
		g->AddView(new BStringView(NULL, "Weather data by Open-Meteo.com (CC BY 4.0)."));
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		_ShowPlace();
		_ShowWeatherStatus();
		return v;
	}

	// The saved place with its flag.
	void
	_ShowPlace()
	{
		Settings weather("weather");
		weather.Load();
		BString city = weather.Get("city", "");
		if (city.Length() == 0) {
			fPlaceLabel->SetText("No place chosen yet");
			fPlaceFlag->SetCountry("");
			return;
		}
		BString text(city);
		BString state = weather.Get("state", "");
		if (state.Length() > 0)
			text << ", " << state;
		BString country = weather.Get("country", "");
		if (country.Length() > 0)
			text << ", " << country;
		fPlaceLabel->SetText(text.String());
		fPlaceFlag->SetCountry(weather.Get("country_code", "").String());
	}

	// What the weather is now and which scene it asks for.
	void
	_ShowWeatherStatus()
	{
		Settings weather("weather");
		weather.Load();
		WeatherNow now;
		LoadWeatherNow(now);
		if (!weather.GetBool("enabled", false)) {
			fWeatherStatus->SetText("The weather is off.");
			fWeatherScene->SetText("");
			return;
		}
		if (!now.valid) {
			fWeatherStatus->SetText("No weather yet. Choose a place.");
			fWeatherScene->SetText("");
			return;
		}
		BString line(now.place);
		line << ": "
			 << Nocturne::WeatherTemperature(now.temperature, weather.Get("units", "c") == "f")
			 << ", " << Nocturne::WeatherKindLabel(Nocturne::WeatherKindForCode(now.code)) << ", "
			 << (now.isDay ? "daytime" : "night");
		fWeatherStatus->SetText(line.String());
		BString scene = Nocturne::WeatherScene(weather, now);
		BString text("Screen saver and lock screen: ");
		if (scene.Length() == 0)
			text << "your groups from the Screen saver page";
		else {
			for (int32 i = 0; i < Nocturne::kSceneCount; i++) {
				if (scene == Nocturne::kSceneKeys[i])
					text << Nocturne::kSceneLabels[i];
			}
		}
		fWeatherScene->SetText(text.String());
	}

	// Asks the weather service in another thread, because it waits for the network.
	void
	_FetchWeather(bool force)
	{
		struct Job {
			BMessenger target;
			bool force;
		};
		Job* job = new Job;
		job->target = BMessenger(this);
		job->force = force;
		thread_id thread = spawn_thread(
			[](void* data) -> int32 {
				Job* job = static_cast<Job*>(data);
				BString error;
				Nocturne::UpdateWeather(job->force, error);
				BMessage done(kMsgWeatherDone);
				done.AddString("error", error.String());
				job->target.SendMessage(&done);
				delete job;
				return 0;
			},
			"weather", B_LOW_PRIORITY, job);
		if (thread < 0) {
			delete job;
			return;
		}
		resume_thread(thread);
	}

	BView*
	_LauncherPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Launcher", NULL));
		g->AddView(
			new BStringView(NULL, "Shortcut: Alt + Space (set in the Shortcuts preferences)."));

		BView* cards = new BView("cards", 0);
		BGroupLayout* cardsLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
		cardsLayout->SetInsets(0);
		cards->SetLayout(cardsLayout);
		cardsLayout->AddView(_FoldersCard());
		cardsLayout->AddView(_SearchCard());
		g->AddView(cards);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	// What the launcher shows before anything is typed: its folders, as it reads them itself.
	BBox*
	_FoldersCard()
	{
		BGroupLayout* layout;
		BBox* card = _Card("Folders, when the box is empty", layout);
		fLauncherFolders = _Check(
			"Show the applications in folders", kMsgLauncher, fLauncher.GetBool("folders", true));
		layout->AddView(fLauncherFolders);

		Nocturne::AppCatalog catalog(false);
		catalog.Scan();
		for (int32 group = 0; group < catalog.CountGroups(); group++) {
			int32 count = 0;
			for (int32 i = 0; i < catalog.CountApps(); i++) {
				if (catalog.AppAt(i)->group == group)
					count++;
			}
			BString text(catalog.GroupName(group));
			text << " (" << count << ")";
			layout->AddView(new BStringView(NULL, text.String()));
		}
		layout->AddView(
			new BStringView(NULL, "Rename and arrange the folders in the launcher."));
		layout->AddItem(BSpaceLayoutItem::CreateGlue());
		return card;
	}

	// The kinds of result the launcher lists once something is typed.
	BBox*
	_SearchCard()
	{
		BGroupLayout* layout;
		BBox* card = _Card("Search results, when you type", layout);
		// each kind with the icon of the app it stands for
		static const struct {
			const char* label;
			const char* key;
			const char* signature;
			const char* path;
		} kKinds[kLauncherKinds] = {{"Applications", "apps", NULL, "/boot/system/apps"},
			{"Mail", "mail", "application/x-vnd.Haiku-Mail", NULL},
			{"People", "people", NULL, "/boot/system/apps/People"},
			{"Files", "files", "application/x-vnd.Be-TRAK", NULL},
			{"Actions", "actions", "application/x-vnd.Nocturne-Launcher", NULL}};
		for (int32 i = 0; i < kLauncherKinds; i++) {
			entry_ref ref;
			bool found = kKinds[i].path != NULL
				? get_ref_for_path(kKinds[i].path, &ref) == B_OK
				: be_roster->FindApp(kKinds[i].signature, &ref) == B_OK;

			fLauncherChecks[i] = _Check(kKinds[i].label, kMsgLauncher,
				fLauncher.GetBool(kKinds[i].key, true));
			BView* row = new BView("row", 0);
			BGroupLayout* rowLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
			rowLayout->SetInsets(0);
			row->SetLayout(rowLayout);
			if (found)
				rowLayout->AddView(new IconView(ref));
			else
				rowLayout->AddItem(BSpaceLayoutItem::CreateHorizontalStrut(24));
			rowLayout->AddView(fLauncherChecks[i]);
			rowLayout->AddItem(BSpaceLayoutItem::CreateGlue());
			layout->AddView(row);
		}
		fLauncherFooter = _Check(
			"Show the BFS query in the footer", kMsgLauncher, fLauncher.GetBool("footer", true));
		layout->AddView(fLauncherFooter);
		layout->AddItem(BSpaceLayoutItem::CreateGlue());
		return card;
	}
	BView*
	_SaverPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Screen saver", NULL));
		g->AddView(new BStringView(NULL, "Images, timing and the widgets around the clock."));
		BView* columns = new BView("columns", 0);
		BGroupLayout* columnsLayout = new BGroupLayout(B_HORIZONTAL, B_USE_BIG_SPACING);
		columnsLayout->SetInsets(0);
		columns->SetLayout(columnsLayout);
		BGroupLayout* leftLayout;
		BBox* left = _Card("Photos, when the weather does not choose", leftLayout);
		BGroupLayout* rightLayout;
		BBox* right = _Card("Around the clock", rightLayout);
		columnsLayout->AddView(left);
		columnsLayout->AddView(right);
		g->AddView(columns);

		static const char* glabels[] = {"Night sky", "Lighthouses", "Winter forest", "Rain", "Forest"};
		static const char* gkeys[] = {"night_sky", "lighthouses", "winter_forest", "rain", "forest"};
		for (int32 i = 0; i < 5; i++) {
			fSaverGroups[i] = _Check(glabels[i], kMsgSaver, fSaver.GetBool(gkeys[i], i == 0));
			leftLayout->AddView(fSaverGroups[i]);
		}
		leftLayout->AddItem(BSpaceLayoutItem::CreateGlue());
		BGroupLayout* timing;
		BBox* timingCard = _Card("Timing and message", timing);
		fInterval = new BSlider(
			"interval", "Seconds per image", new BMessage(kMsgSaverInterval), 5, 120, B_HORIZONTAL);
		fInterval->SetValue(fSaver.GetInt("seconds", 30));
		fInterval->SetHashMarks(B_HASH_MARKS_BOTTOM);
		fInterval->SetHashMarkCount(5);
		fInterval->SetLimitLabels("5", "120");
		fInterval->SetTarget(this);
		timing->AddView(fInterval);
		fFade = _Check("Crossfade between images", kMsgSaver, fSaver.GetBool("fade", true));
		timing->AddView(fFade);
		static const char* wlabels[] = {"Clock and date", "Moon phase with sunrise or sunset",
			"Now playing", "Battery", "Haiku of the day", "Updates ready", "Away since",
			"Group name and photo credit"};
		static const char* wkeys[] = {
			"clock", "moon", "now_playing", "battery", "haiku", "updates", "away_since", "credit"};
		for (int32 i = 0; i < 8; i++) {
			fWidgets[i] = _Check(wlabels[i], kMsgSaver, fSaver.GetBool(wkeys[i], true));
			rightLayout->AddView(fWidgets[i]);
		}
		rightLayout->AddItem(BSpaceLayoutItem::CreateGlue());
		fOwner = new BTextControl(
			"Owner message:", fSaver.Get("owner_message", "").String(), new BMessage(kMsgOwner));
		fOwner->SetTarget(this);
		timing->AddView(fOwner);
		g->AddView(timingCard);
		BButton* test = new BButton("Test screen saver", new BMessage(kMsgSaverTest));
		test->SetTarget(this);
		test->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		g->AddView(test);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView*
	_AppsPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Apps", NULL));
		g->AddView(
			new BStringView(NULL, "Install the Nocturne fonts, starter apps and optional apps."));

		static const struct {
			const char* name;
			const char* note;
			const char* packages;
		} rows[kInstallRows] = {
			{"Inter and JetBrains Mono", "The Nocturne fonts", "inter jetbrains_mono"},
			{"IBM Plex", "Another font family", "ibm_plex"},
			{"DejaVu", "A font family with wide language coverage", "dejavu"},
			{"Nocturne starter apps", "Mail, media and other everyday apps", "nocturne_desktop"},
			{"Optional apps", "LibreOffice", "nocturne_desktop_extras"},
		};

		for (int32 i = 0; i < kInstallRows; i++) {
			fInstallPackages[i] = rows[i].packages;
			BStringView* name = new BStringView(NULL, rows[i].name);
			BFont bold(be_bold_font);
			name->SetFont(&bold);
			BStringView* note = new BStringView(NULL, rows[i].note);
			note->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
			fInstallStates[i] = new BStringView(NULL, "");
			float stateWidth = be_plain_font->StringWidth("Not installed") + 24;
			fInstallStates[i]->SetExplicitMinSize(BSize(stateWidth, B_SIZE_UNSET));
			fInstallStates[i]->SetExplicitMaxSize(BSize(stateWidth, B_SIZE_UNSET));

			BMessage* message = new BMessage(kMsgInstall);
			message->AddString("packages", rows[i].packages);
			fInstallButtons[i] = new BButton("Install", message);
			float buttonWidth = be_plain_font->StringWidth("Reinstall") + 40;
			fInstallButtons[i]->SetExplicitMinSize(BSize(buttonWidth, B_SIZE_UNSET));
			fInstallButtons[i]->SetExplicitMaxSize(BSize(buttonWidth, B_SIZE_UNSET));

			BGroupView* row = new BGroupView(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
			row->GroupLayout()->SetInsets(14, 8, 14, 8);
			BGroupLayout* text = new BGroupLayout(B_VERTICAL, 0);
			BView* textView = new BView(NULL, 0);
			textView->SetLayout(text);
			textView->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
			text->AddView(name);
			text->AddView(note);
			row->GroupLayout()->AddView(textView, 100.0f);
			row->GroupLayout()->AddView(fInstallStates[i], 0.0f);
			row->GroupLayout()->AddView(fInstallButtons[i], 0.0f);
			BGroupLayout* cardLayout;
			BBox* card = _Panel(cardLayout);
			// room for the border, which the row would cover
			cardLayout->SetInsets(2);
			cardLayout->AddView(row);
			g->AddView(card);
		}

		g->AddItem(BSpaceLayoutItem::CreateGlue());
		fInstallStatus = new BStringView(NULL, "");
		g->AddView(fInstallStatus);
		fInstallBar = new ProgressBar();
		g->AddView(fInstallBar);
		_UpdateInstallRows();
		return v;
	}

	// Shows which row is installed and keeps the buttons off while pkgman runs.
	void
	_UpdateInstallRows()
	{
		for (int32 i = 0; i < kInstallRows; i++) {
			bool installed = PackagesInstalled(fInstallPackages[i]);
			fInstallStates[i]->SetText(installed ? "Installed" : "Not installed");
			fInstallButtons[i]->SetLabel(installed ? "Reinstall" : "Install");
			fInstallButtons[i]->SetEnabled(!fInstalling);
		}
	}

	// A panel of the Reset page: a rounded box with a layout inside.
	BBox*
	_Panel(BGroupLayout*& layout)
	{
		BBox* box = new BBox("panel");
		layout = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
		layout->SetInsets(B_USE_BIG_INSETS);
		box->SetLayout(layout);
		return box;
	}

	// One side of the Reset page: an icon, a title, a line on what it does, the details and its
	// button.
	BView*
	_ResetCard(const entry_ref& iconRef, const char* title, const char* summary,
		const char* const* lines, int32 lineCount, const char* button, uint32 what, bool primary)
	{
		BGroupLayout* layout;
		BBox* card = _Panel(layout);

		IconView* icon = new IconView(iconRef, 48);
		icon->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		layout->AddView(icon);
		BStringView* name = new BStringView(NULL, title);
		BFont big(be_bold_font);
		big.SetSize(big.Size() * 1.3f);
		name->SetFont(&big);
		layout->AddView(name);
		layout->AddView(new BStringView(NULL, summary));

		for (int32 i = 0; i < lineCount; i++) {
			BStringView* line = new BStringView(NULL, lines[i]);
			line->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
			layout->AddView(line);
		}
		layout->AddItem(BSpaceLayoutItem::CreateGlue());
		BButton* action = new BButton(button, new BMessage(what));
		if (primary)
			action->MakeDefault(true);
		action->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		layout->AddView(action);
		return card;
	}

	BView*
	_ResetPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Reset", NULL));
		g->AddView(new BStringView(NULL, "Go back to Nocturne's defaults, or to stock Haiku."));

		// the icon of this app stands for Nocturne; Haiku's own logo is the About app's icon
		app_info info;
		be_app->GetAppInfo(&info);
		entry_ref haikuRef;
		BPath haikuPath;
		find_directory(B_SYSTEM_APPS_DIRECTORY, &haikuPath);
		haikuPath.Append("AboutSystem");
		get_ref_for_path(haikuPath.Path(), &haikuRef);

		static const char* const kNocturneLines[] = {"Dark palette and amber accent,",
			"Inter and JetBrains Mono fonts,", "the top bar and dock, and the Nocturne wallpaper."};
		static const char* const kHaikuLines[] = {"Haiku's own colors and windows,",
			"original fonts, the classic Deskbar and", "start menu, and the default blue wallpaper."};

		BView* cards = new BView("cards", 0);
		BGroupLayout* cardsLayout = new BGroupLayout(B_HORIZONTAL, B_USE_BIG_SPACING);
		cardsLayout->SetInsets(0);
		cards->SetLayout(cardsLayout);
		cardsLayout->AddView(_ResetCard(info.ref, "Nocturne Defaults",
			"Restore Nocturne's signature look.", kNocturneLines, 3,
			"Restore Nocturne Defaults", kMsgResetDefaults, true));
		cardsLayout->AddView(_ResetCard(haikuRef, "Stock Haiku",
			"Switch back to the classic Haiku experience.", kHaikuLines, 3,
			"Switch to Stock Haiku", kMsgResetStock, false));
		g->AddView(cards);

		BGroupLayout* noteLayout;
		BBox* note = _Panel(noteLayout);
		noteLayout->SetInsets(B_USE_DEFAULT_SPACING);
		noteLayout->AddView(new BStringView(NULL, "Your settings and user documents are "
			"preserved. Applications that are currently open will adapt once restarted."));
		g->AddView(note);

		BGroupLayout* dangerLayout;
		BBox* danger = _Panel(dangerLayout);
		BButton* remove = new BButton("Remove Nocturne" B_UTF8_ELLIPSIS, new BMessage(kMsgRemove));
		remove->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		dangerLayout->AddView(remove);
		BStringView* warning = new BStringView(NULL, "Removes Nocturne completely from your "
			"system: stock Haiku comes back and all Nocturne files and settings are deleted.");
		warning->SetHighColor(ui_color(B_FAILURE_COLOR));
		dangerLayout->AddView(warning);
		g->AddView(danger);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	Settings fAppearance, fLayout, fLauncher, fSaver;
	BListView* fPages;
	ThemeRow* fThemeRows[kThemeCount];
	BMenu* fAccentMenu;
	BMenu* fFontMenu;
	ThumbnailView* fWallpaperThumbs[kDesktops];
	BStringView* fWallpaperTitles[kDesktops];
	BStringView* fProfile;
	BTextControl* fSearch;
	BPopUpMenu* fWallpaperMenus[kDesktops];
	BFilePanel* fWallpaperPanel;
	int32 fWallpaperDesktop;
	BCardLayout* fCards;
	BCheckBox* fLookBox;
	BStringView* fFontNote;
	BCheckBox* fLauncherChecks[kLauncherKinds];
	BCheckBox* fLauncherFooter;
	BCheckBox* fLauncherFolders;
	BCheckBox* fDockHide;
	BCheckBox* fDockCover;
	BSlider* fDockTransparency;
	BSlider* fTopBarTransparency;
	BCheckBox* fSaverGroups[5];
	BCheckBox* fWeatherEnabled;
	BCheckBox* fWeatherBar;
	BCheckBox* fWeatherSaver;
	BStringView* fPlaceLabel;
	FlagView* fPlaceFlag;
	BStringView* fWeatherStatus;
	BStringView* fWeatherScene;
	BCheckBox* fFade;
	BCheckBox* fWidgets[8];
	BSlider* fInterval;
	BTextControl* fOwner;
	const char* fInstallPackages[kInstallRows];
	BStringView* fInstallStates[kInstallRows];
	BButton* fInstallButtons[kInstallRows];
	BStringView* fInstallStatus;
	ProgressBar* fInstallBar;
	bool fInstalling;
};


class SettingsApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "SettingsApp")
	SettingsApp()
		:
		BApplication(kSignature),
		fWindow(NULL)
	{
	}

	virtual void
	ReadyToRun()
	{
		Nocturne::Log::Info("ready");
		fWindow = new SettingsWindow();
		fWindow->Show();
		if (fPage.Length() > 0)
			_ShowPage();

		// Nocturne is not switched on yet: show the welcome
		Nocturne::Settings appearance("appearance");
		appearance.Load();
		if (appearance.Get("look", "").Length() == 0)
			(new WelcomeWindow(BMessenger(this)))->Show();
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		if (message->what == kMsgTurnOn) {
			RunNocturneTool("nocturne_activate", ">/dev/null 2>&1 &");
			return;
		}
		BApplication::MessageReceived(message);
	}

	virtual void
	ArgvReceived(int32 argc, char** argv)
	{
		if (argc < 2)
			return;
		// the last argument is the page, whether or not the roster added the program name
		fPage = argv[argc - 1];
		if (fWindow != NULL)
			_ShowPage();
	}

private:
	void
	_ShowPage()
	{
		BMessage message(kMsgShowPage);
		message.AddString("page", fPage.String());
		fWindow->PostMessage(&message);
	}

	SettingsWindow* fWindow;
	BString fPage;
};


int
main()
{
	Nocturne::Log::Start("NocturneSettings");
	try {
		SettingsApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
