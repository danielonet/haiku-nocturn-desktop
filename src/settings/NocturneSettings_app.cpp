// Nocturne Settings: one app for every part of the desktop. Pages for
// Appearance, Layout, Launcher, Screen saver, Apps and Reset. Changes apply
// right away. Settings live in ~/config/settings/Nocturne, one file per
// component, watched by the component that reads it.
#include <Alert.h>
#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <CardLayout.h>
#include <CheckBox.h>
#include <Font.h>
#include <FindDirectory.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <Menu.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <Roster.h>
#include <ScrollView.h>
#include <Slider.h>
#include <StringView.h>
#include <TextControl.h>
#include <View.h>
#include <Window.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <DecoratorPrivate.h>
#include <InterfacePrivate.h>

#include "NocturnePalette.h"
#include "NocturneSettings.h"

using namespace Nocturne;

// private font call, declared by Appearance the same way
extern void _set_system_font_(const char* which, font_family family,
	font_style style, float size);

static const char* kSignature = "application/x-vnd.Nocturne-Settings";
static const char* kDockSignature = "application/x-vnd.Nocturne-Dock";
static const char* kDeskbarSignature = "application/x-vnd.Be-TSKB";

enum {
	kMsgPage = 'page',
	kMsgPalette = 'palt',
	kMsgAccent = 'accn',
	kMsgFontSet = 'fset',
	kMsgNocturneLook = 'nlok',
	kMsgLayout = 'layo',
	kMsgSaver = 'sver',
	kMsgSaverInterval = 'sint',
	kMsgLauncher = 'lnch',
	kMsgOwner = 'ownr',
	kMsgInstall = 'inst',
	kMsgResetDefaults = 'rdef',
	kMsgResetStock = 'rstk'
};

struct FontSet {
	const char* name;
	const char *plainFamily, *plainStyle, *boldFamily, *boldStyle,
		*fixedFamily, *fixedStyle;
	const char* package;
};

static const FontSet kFontSets[] = {
	{ "Inter with JetBrains Mono (Nocturne default)", "Inter", "Regular",
		"Inter", "SemiBold", "JetBrains Mono", "Regular", "inter" },
	{ "IBM Plex Sans with IBM Plex Mono", "IBM Plex Sans", "Regular",
		"IBM Plex Sans", "Bold", "IBM Plex Mono", "Regular", "ibm_plex" },
	{ "DejaVu Sans with DejaVu Sans Mono", "DejaVu Sans", "Book",
		"DejaVu Sans", "Bold", "DejaVu Sans Mono", "Book", "dejavu" },
	{ "Noto Sans with Noto Sans Mono (Haiku default)", "Noto Sans", "Regular",
		"Noto Sans", "Bold", "Noto Sans Mono", "Regular", "noto" },
};
static const int kFontSetCount = sizeof(kFontSets) / sizeof(kFontSets[0]);


static bool
HasStyle(const char* family, const char* style)
{
	int32 styles = count_font_styles((char*)family);
	for (int32 i = 0; i < styles; i++) {
		font_style name;
		uint32 flags;
		if (get_font_style((char*)family, i, &name, &flags) == B_OK
			&& strcmp(name, style) == 0)
			return true;
	}
	return false;
}


static bool
FontSetAvailable(const FontSet& set)
{
	return HasStyle(set.plainFamily, set.plainStyle)
		&& HasStyle(set.boldFamily, set.boldStyle)
		&& HasStyle(set.fixedFamily, set.fixedStyle);
}


// Returns false (and changes nothing) when a font of the set is missing.
static bool
ApplyFontSet(int index, float size)
{
	if (index < 0 || index >= kFontSetCount)
		return false;
	const FontSet& s = kFontSets[index];
	if (!FontSetAvailable(s))
		return false;
	_set_system_font_("plain", (char*)s.plainFamily, (char*)s.plainStyle, size);
	_set_system_font_("bold", (char*)s.boldFamily, (char*)s.boldStyle, size);
	_set_system_font_("fixed", (char*)s.fixedFamily, (char*)s.fixedStyle, size);
	_set_system_font_("menu", (char*)s.plainFamily, (char*)s.plainStyle, size);
	return true;
}


static void
ApplyNocturneLook(bool nocturne)
{
	BPath path;
	find_directory(B_USER_NONPACKAGED_ADDONS_DIRECTORY, &path);
	BPath decor(path), look(path);
	decor.Append("decorators/Nocturne");
	look.Append("control_look/NocturneControlLook");
	BPrivate::set_decorator(BString(nocturne ? decor.Path() : "Default"));
	BPrivate::set_control_look(BString(nocturne ? look.Path() : ""));
}


static void
QuitApp(const char* signature)
{
	BMessenger(signature).SendMessage(B_QUIT_REQUESTED);
}


static void
ApplyNocturneLayout(bool dock)
{
	if (dock) {
		QuitApp(kDeskbarSignature);
		if (!be_roster->IsRunning(kDockSignature))
			be_roster->Launch(kDockSignature);
	} else {
		QuitApp(kDockSignature);
		if (!be_roster->IsRunning(kDeskbarSignature)) {
			BPath p;
			find_directory(B_SYSTEM_DIRECTORY, &p);
			p.Append("Deskbar");
			entry_ref ref;
			if (get_ref_for_path(p.Path(), &ref) == B_OK)
				be_roster->Launch(&ref);
		}
	}
}


static void
RunInTerminal(const char* title, const char* command)
{
	const char* args[] = { "-t", title, "/bin/sh", "-c", command, NULL };
	be_roster->Launch("application/x-vnd.Haiku-Terminal", 5, args);
}


class SettingsWindow : public BWindow {
public:
	SettingsWindow()
		:
		BWindow(BRect(120, 90, 1000, 640), "Nocturne Settings",
			B_TITLED_WINDOW, B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
		fAppearance("appearance"), fLayout("layout"), fLauncher("launcher"),
		fSaver("screensaver")
	{
		fAppearance.Load();
		fLayout.Load();
		fLauncher.Load();
		fSaver.Load();
		_Build();
	}

	virtual void MessageReceived(BMessage* m)
	{
		switch (m->what) {
			case kMsgPage:
			{
				int32 i = fPages->CurrentSelection();
				if (i >= 0)
					fCards->SetVisibleItem(i);
				break;
			}
			case kMsgPalette:
			{
				const char* v;
				if (m->FindString("value", &v) == B_OK)
					_SetPalette(v);
				break;
			}
			case kMsgAccent:
			{
				int32 i;
				if (m->FindInt32("index", &i) == B_OK) {
					fAppearance.Set("accent", kAccentNames[i]);
					fAppearance.Save();
					_ApplyColors();
				}
				break;
			}
			case kMsgFontSet:
			{
				int32 i;
				if (m->FindInt32("index", &i) != B_OK)
					break;
				float size = (float)fAppearance.GetInt("fontsize", 12);
				if (ApplyFontSet(i, size)) {
					fAppearance.SetInt("fontset", i);
					fAppearance.Save();
					fFontNote->SetText("Applied. Running apps pick up the new fonts when reopened.");
				} else {
					fFontNote->SetText(BString("Not installed yet. Install it from the Apps page: pkgman install ")
						<< kFontSets[i].package);
				}
				break;
			}
			case kMsgNocturneLook:
			{
				bool on = fLookBox->Value() == B_CONTROL_ON;
				ApplyNocturneLook(on);
				fAppearance.Set("look", on ? "nocturne" : "stock");
				fAppearance.Save();
				break;
			}
			case kMsgLayout:
			{
				const char* v;
				if (m->FindString("value", &v) == B_OK) {
					fLayout.Set("mode", v);
					fLayout.Save();
					ApplyNocturneLayout(strcmp(v, "dock") == 0);
				}
				break;
			}
			case kMsgLauncher:
			case kMsgSaver:
			case kMsgSaverInterval:
			case kMsgOwner:
				_SaveComponentPages();
				break;
			case kMsgInstall:
			{
				const char* pkgs;
				if (m->FindString("packages", &pkgs) == B_OK) {
					BString cmd("pkgman install -y ");
					cmd << pkgs << "; echo; echo Done. You can close this window.; read x";
					RunInTerminal("Nocturne: install", cmd.String());
				}
				break;
			}
			case kMsgResetDefaults:
				_Reset(false);
				break;
			case kMsgResetStock:
				_Reset(true);
				break;
			default:
				BWindow::MessageReceived(m);
		}
	}

private:
	BRadioButton* _Radio(const char* label, uint32 what, const char* value,
		bool on)
	{
		BMessage* m = new BMessage(what);
		m->AddString("value", value);
		BRadioButton* r = new BRadioButton(label, m);
		r->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
		return r;
	}

	BCheckBox* _Check(const char* label, uint32 what, bool on)
	{
		BCheckBox* c = new BCheckBox(label, new BMessage(what));
		c->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
		return c;
	}

	BStringView* _Title(const char* title, const char* sub)
	{
		BStringView* t = new BStringView(NULL, title);
		BFont f(be_bold_font);
		f.SetSize(f.Size() * 1.6f);
		t->SetFont(&f);
		(void)sub;
		return t;
	}

	void _SetPalette(const char* value)
	{
		fAppearance.Set("palette", value);
		fAppearance.Save();
		if (strcmp(value, "stock") == 0) {
			set_ui_colors(NULL);
			ApplyNocturneLook(false);
			fLookBox->SetValue(B_CONTROL_OFF);
		} else
			_ApplyColors();
	}

	void _ApplyColors()
	{
		BString palette = fAppearance.Get("palette", "dark");
		if (palette == "stock")
			return;
		ApplyPalette(KindFromName(palette.String()),
			AccentIndexFor(fAppearance.Get("accent", "Yellow").String()));
	}

	void _SaveComponentPages()
	{
		static const char* kLauncherGroups[] = { "apps", "mail", "people", "files", "actions" };
		for (int i = 0; i < 5; i++)
			fLauncher.SetBool(kLauncherGroups[i], fLauncherChecks[i]->Value() == B_CONTROL_ON);
		fLauncher.SetBool("footer", fLauncherFooter->Value() == B_CONTROL_ON);
		fLauncher.Save();

		static const char* kGroups[] = { "night_sky", "lighthouses", "winter_forest" };
		for (int i = 0; i < 3; i++)
			fSaver.SetBool(kGroups[i], fSaverGroups[i]->Value() == B_CONTROL_ON);
		fSaver.SetInt("seconds", fInterval->Value());
		fSaver.SetBool("fade", fFade->Value() == B_CONTROL_ON);
		static const char* kWidgets[] = { "clock", "moon", "now_playing", "battery",
			"haiku", "updates", "away_since", "credit" };
		for (int i = 0; i < 8; i++)
			fSaver.SetBool(kWidgets[i], fWidgets[i]->Value() == B_CONTROL_ON);
		fSaver.Set("owner_message", fOwner->Text());
		fSaver.Save();
	}

	void _Reset(bool stock)
	{
		if (stock) {
			set_ui_colors(NULL);
			ApplyNocturneLook(false);
			ApplyFontSet(3, 12);
			ApplyNocturneLayout(false);
			fAppearance.Set("palette", "stock");
			fAppearance.Set("look", "stock");
			fAppearance.Set("fontset", "3");
			fLayout.Set("mode", "deskbar");
		} else {
			fAppearance.Set("palette", "dark");
			fAppearance.Set("accent", "Yellow");
			fAppearance.Set("look", "nocturne");
			fAppearance.Set("fontset", "0");
			fLayout.Set("mode", "dock");
			_ApplyColors();
			ApplyNocturneLook(true);
			ApplyFontSet(0, 12);
		}
		fAppearance.Save();
		fLayout.Save();
		BAlert* a = new BAlert("Reset",
			stock ? "Haiku is back to its stock look. Apps that are already open "
				"change when you reopen them."
			: "Nocturne defaults are back: dark palette, yellow accent, Inter "
				"fonts and the dock. Reopen apps to see the controls.",
			"OK");
		a->Go(NULL);
	}

	void _Build()
	{
		fPages = new BListView();
		const char* names[] = { "Appearance", "Layout", "Launcher", "Screen saver",
			"Apps", "Reset" };
		for (int i = 0; i < 6; i++)
			fPages->AddItem(new BStringItem(names[i]));
		fPages->SetSelectionMessage(new BMessage(kMsgPage));
		fPages->Select(0);
		BScrollView* pages = new BScrollView("pages", fPages, 0, false, false,
			B_NO_BORDER);
		pages->SetExplicitMinSize(BSize(190, B_SIZE_UNSET));
		pages->SetExplicitMaxSize(BSize(190, B_SIZE_UNLIMITED));

		BView* cards = new BView("cards", 0);
		fCards = new BCardLayout();
		cards->SetLayout(fCards);
		fCards->AddView(_AppearancePage());
		fCards->AddView(_LayoutPage());
		fCards->AddView(_LauncherPage());
		fCards->AddView(_SaverPage());
		fCards->AddView(_AppsPage());
		fCards->AddView(_ResetPage());

		BLayoutBuilder::Group<>(this, B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.SetInsets(0)
			.Add(pages)
			.Add(cards, 3.0f)
			.End();
	}

	BView* _Page(BGroupLayout*& g)
	{
		BView* v = new BView("page", 0);
		g = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
		v->SetLayout(g);
		g->SetInsets(B_USE_BIG_INSETS);
		return v;
	}

	BView* _AppearancePage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Appearance", NULL));
		g->AddView(new BStringView(NULL,
			"How windows and controls look, the palette, the accent color and fonts."));
		BString pal = fAppearance.Get("palette", "dark");
		g->AddView(_Radio("Nocturne Dark: night colors, yellow tab", kMsgPalette, "dark", pal == "dark"));
		g->AddView(_Radio("Nocturne Sepia: warm paper, brown ink", kMsgPalette, "sepia", pal == "sepia"));
		g->AddView(_Radio("Haiku: the stock look", kMsgPalette, "stock", pal == "stock"));

		BPopUpMenu* accent = new BPopUpMenu("accent");
		int cur = AccentIndexFor(fAppearance.Get("accent", "Yellow").String());
		for (int i = 0; i < 7; i++) {
			BMessage* m = new BMessage(kMsgAccent);
			m->AddInt32("index", i);
			BMenuItem* item = new BMenuItem(kAccentNames[i], m);
			item->SetMarked(i == cur);
			accent->AddItem(item);
		}
		g->AddView(new BMenuField("Accent color:", accent));

		fLookBox = _Check("Use Nocturne window tabs and flat controls (reopen apps to see the controls)",
			kMsgNocturneLook, fAppearance.Get("look", "nocturne") == "nocturne");
		g->AddView(fLookBox);

		BPopUpMenu* fonts = new BPopUpMenu("fonts");
		int fcur = fAppearance.GetInt("fontset", 0);
		for (int i = 0; i < kFontSetCount; i++) {
			BMessage* m = new BMessage(kMsgFontSet);
			m->AddInt32("index", i);
			BString label(kFontSets[i].name);
			if (!FontSetAvailable(kFontSets[i]))
				label << " (not installed)";
			BMenuItem* item = new BMenuItem(label.String(), m);
			item->SetMarked(i == fcur);
			fonts->AddItem(item);
		}
		g->AddView(new BMenuField("Font set:", fonts));
		fFontNote = new BStringView(NULL, "");
		g->AddView(fFontNote);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView* _LayoutPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Layout", NULL));
		g->AddView(new BStringView(NULL,
			"Where the app list, the clock and the status icons live."));
		BString mode = fLayout.Get("mode", "dock");
		g->AddView(_Radio("Top bar and dock, with a start button", kMsgLayout, "dock", mode == "dock"));
		g->AddView(_Radio("Deskbar: Haiku's own, in the top-right corner", kMsgLayout, "deskbar", mode == "deskbar"));
		g->AddView(new BStringView(NULL,
			"Switching starts or quits the Nocturne dock and the Deskbar right away."));
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView* _LauncherPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Launcher", NULL));
		g->AddView(new BStringView(NULL, "Shortcut: Alt + Space (set in the Shortcuts preferences)."));
		static const char* labels[] = { "Apps", "Mail", "People", "Files", "Actions" };
		static const char* keys[] = { "apps", "mail", "people", "files", "actions" };
		for (int i = 0; i < 5; i++) {
			fLauncherChecks[i] = _Check(labels[i], kMsgLauncher, fLauncher.GetBool(keys[i], true));
			g->AddView(fLauncherChecks[i]);
		}
		fLauncherFooter = _Check("Show the BFS query in the footer", kMsgLauncher,
			fLauncher.GetBool("footer", true));
		g->AddView(fLauncherFooter);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView* _SaverPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Screen saver", NULL));
		g->AddView(new BStringView(NULL, "Images, timing and the widgets around the clock."));
		static const char* glabels[] = { "Night sky", "Lighthouses", "Winter forest" };
		static const char* gkeys[] = { "night_sky", "lighthouses", "winter_forest" };
		for (int i = 0; i < 3; i++) {
			fSaverGroups[i] = _Check(glabels[i], kMsgSaver, fSaver.GetBool(gkeys[i], i == 0));
			g->AddView(fSaverGroups[i]);
		}
		fInterval = new BSlider("interval", "Seconds per image", new BMessage(kMsgSaverInterval),
			5, 120, B_HORIZONTAL);
		fInterval->SetValue(fSaver.GetInt("seconds", 30));
		fInterval->SetHashMarks(B_HASH_MARKS_BOTTOM);
		fInterval->SetHashMarkCount(5);
		fInterval->SetLimitLabels("5", "120");
		fInterval->SetTarget(this);
		g->AddView(fInterval);
		fFade = _Check("Crossfade between images", kMsgSaver, fSaver.GetBool("fade", true));
		g->AddView(fFade);
		static const char* wlabels[] = { "Clock and date", "Moon phase with sunrise or sunset",
			"Now playing", "Battery", "Haiku of the day", "Updates ready", "Away since",
			"Group name and photo credit" };
		static const char* wkeys[] = { "clock", "moon", "now_playing", "battery", "haiku",
			"updates", "away_since", "credit" };
		for (int i = 0; i < 8; i++) {
			fWidgets[i] = _Check(wlabels[i], kMsgSaver, fSaver.GetBool(wkeys[i], true));
			g->AddView(fWidgets[i]);
		}
		fOwner = new BTextControl("Owner message:", fSaver.Get("owner_message", "").String(),
			new BMessage(kMsgOwner));
		fOwner->SetTarget(this);
		g->AddView(fOwner);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView* _AppsPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Apps", NULL));
		g->AddView(new BStringView(NULL, "Install the Nocturne fonts, starter apps and optional apps."));
		struct { const char* label; const char* packages; } rows[] = {
			{ "Install Inter and JetBrains Mono", "inter jetbrains_mono" },
			{ "Install IBM Plex", "ibm_plex" },
			{ "Install DejaVu", "dejavu" },
			{ "Install the Nocturne starter apps", "nocturne_desktop" },
			{ "Install the optional apps (LibreOffice)", "nocturne_desktop_extras" },
		};
		for (int i = 0; i < 5; i++) {
			BMessage* m = new BMessage(kMsgInstall);
			m->AddString("packages", rows[i].packages);
			g->AddView(new BButton(rows[i].label, m));
		}
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView* _ResetPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Reset", NULL));
		g->AddView(new BStringView(NULL, "Go back to Nocturne's defaults, or to stock Haiku."));
		g->AddView(new BButton("Nocturne defaults", new BMessage(kMsgResetDefaults)));
		g->AddView(new BButton("Stock Haiku", new BMessage(kMsgResetStock)));
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	Settings	fAppearance, fLayout, fLauncher, fSaver;
	BListView*	fPages;
	BCardLayout* fCards;
	BCheckBox*	fLookBox;
	BStringView* fFontNote;
	BCheckBox*	fLauncherChecks[5];
	BCheckBox*	fLauncherFooter;
	BCheckBox*	fSaverGroups[3];
	BCheckBox*	fFade;
	BCheckBox*	fWidgets[8];
	BSlider*	fInterval;
	BTextControl* fOwner;
};


class SettingsApp : public BApplication {
public:
	SettingsApp() : BApplication(kSignature) {}
	virtual void ReadyToRun() { (new SettingsWindow())->Show(); }
};


int
main()
{
	SettingsApp app;
	app.Run();
	return 0;
}
