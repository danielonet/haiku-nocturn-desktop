/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Launcher: a 720px search box near the top of the screen. Results
// come from live BFS queries (apps, mail, people, files) plus a few built-in
// actions. Arrow keys move, Enter opens, Tab switches group, Esc closes.
// Run it again (or bind it to a key in Shortcuts) to show or hide it.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Application.h>
#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Font.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Node.h>
#include <NodeInfo.h>
#include <OS.h>
#include <ObjectList.h>
#include <Path.h>
#include <Query.h>
#include <Roster.h>
#include <Screen.h>
#include <TextView.h>
#include <View.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "NocturneSettings.h"

using namespace Nocturne;

static const char* kSignature = "application/x-vnd.Nocturne-Launcher";

enum {
	kMsgQueryChanged = 'qchg',
	kMsgQueryUpdate = 'qupd',
	kMsgStartSearch = 'qsrt',
	kMsgSearchDone = 'qdon',
	kWidth = 720,
	kRowHeight = 50,
	kHeaderHeight = 22,
	kInputHeight = 66,
	kChipsHeight = 50,
	kFooterHeight = 34,
	kMaxPerGroup = 5,
	kMaxScannedPerGroup = 200,
	kMinQueryLength = 2,
	// a search for two letters matches a lot of the disk: give people time to type the third
	kShortQueryDelay = 2000000,
	kQueryDelay = 100000
};


enum Group {
	kApps,
	kMail,
	kPeople,
	kFiles,
	kActionGroup,
	kGroupCount
};


static const char* kGroupTitles[kGroupCount] = {"APPS", "MAIL", "PEOPLE", "FILES", "ACTIONS"};
static const char* kGroupKeys[kGroupCount] = {"apps", "mail", "people", "files", "actions"};

struct Result {
	Group group;
	BString title;
	BString subtitle;
	entry_ref ref;
	int32 action; // >= 0: built-in action
	BBitmap* icon;
};


static BBitmap*
IconFor(const entry_ref& ref, icon_size size = B_LARGE_ICON)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (BNodeInfo::GetTrackerIcon(&ref, icon, size) != B_OK) {
		delete icon;
		return NULL;
	}
	return icon;
}


// Built-in actions.
struct Action {
	const char* title;
	const char* subtitle;
	const char* signature;
	const char* path;
};


static const Action kActions[] = {
	{"Open Nocturne Settings", "Palette, layout, launcher, screen saver",
		"application/x-vnd.Nocturne-Settings", NULL},
	{"Open Appearance", "Haiku preferences: fonts, colors, look and feel",
		"application/x-vnd.Haiku-Appearance", NULL},
	{"Open Shortcuts", "Haiku preferences: key bindings", "application/x-vnd.Haiku-Shortcuts",
		NULL},
	{"Open Terminal", "Command line", "application/x-vnd.Haiku-Terminal", NULL},
	{"Open the Home folder", "Tracker", NULL, "/boot/home"},
	{"Restart", "Restart the computer", NULL, "restart"},
	{"Shut down", "Turn the computer off", NULL, "shutdown"},
};
static const int32 kActionCount = sizeof(kActions) / sizeof(kActions[0]);

static BBitmap*
IconForAction(const Action& action)
{
	entry_ref ref;
	if (action.signature != NULL) {
		if (be_roster->FindApp(action.signature, &ref) != B_OK)
			return NULL;
		return IconFor(ref);
	}
	if (strcmp(action.path, "restart") == 0 || strcmp(action.path, "shutdown") == 0) {
		// these have no file of their own: use the boot volume's icon
		BVolume boot;
		BVolumeRoster().GetBootVolume(&boot);
		BBitmap* icon = new BBitmap(BRect(0, 0, B_LARGE_ICON - 1, B_LARGE_ICON - 1), B_RGBA32);
		if (boot.GetIcon(icon, B_LARGE_ICON) != B_OK) {
			delete icon;
			return NULL;
		}
		return icon;
	}
	if (get_ref_for_path(action.path, &ref) != B_OK)
		return NULL;
	return IconFor(ref);
}


class LauncherWindow;

class ResultView : public BView {
public:
	ResultView(LauncherWindow* owner);
	virtual ~ResultView();
	virtual void Draw(BRect update);
	virtual void MouseDown(BPoint where);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*);
	void SetResults(const BObjectList<Result, true>& results, const char* queryText);
	void Move(int32 delta);
	void SelectNextGroup();
	void OpenSelected();
	void SetSearching(bool searching);

	void
	SetGroupFilter(int32 group)
	{
		fFilter = group;
		Rebuild();
	}

	float PreferredHeight() const;

private:
	void Rebuild();
	BRect RowRect(int32 visibleIndex, int32* groupHeaderAbove) const;

	struct Row {
		bool header;
		int32 result;
		Group group;
	};

	LauncherWindow* fOwner;
	BObjectList<Result, true> fAll;
	BObjectList<Result, false> fShown;
	Row* fRows;
	int32 fRowCount;
	int32 fSelected; // index into fRows
	int32 fFilter; // -1 all
	BString fFooter;
	bool fSearching;
};


class InputView : public BTextView {
public:
	InputView(BRect frame, LauncherWindow* owner);
	virtual void InsertText(
		const char* text, int32 length, int32 offset, const text_run_array* runs);
	virtual void DeleteText(int32 start, int32 finish);

private:
	LauncherWindow* fOwner;
};


class LauncherWindow : public BWindow {
public:
	LauncherWindow();

	virtual bool
	QuitRequested()
	{
		Hide();
		return false;
	}

	virtual void DispatchMessage(BMessage* message, BHandler* handler);
	virtual void MessageReceived(BMessage* message);
	virtual void WindowActivated(bool active);
	void Toggle();
	void QueryChanged();

	void
	Close()
	{
		Hide();
	}

	Settings fSettings;

private:
	void _TextChanged();
	void _StartSearch();
	void _SearchDone(BMessage* message);
	void _ShowResults();
	void _ClearResults();

	InputView* fInput;
	ResultView* fResults;
	BObjectList<Result, true> fResultList;
	BQuery* fLiveQuery[kGroupCount];
	BMessageRunner* fSearchTimer;
	bool fSearching;
	bool fSearchWanted;
	int32 fLatestGeneration;
	// bumped on every change of the text; the search thread reads it to give up early
};


// ---------------------------------------------------------------- input

InputView::InputView(BRect frame, LauncherWindow* owner)
	:
	BTextView(frame, "query", BRect(0, 0, frame.Width(), frame.Height()), B_FOLLOW_LEFT_RIGHT,
		B_WILL_DRAW),
	fOwner(owner)
{
	BFont font(be_plain_font);
	font.SetSize(22);
	SetFontAndColor(&font);
	SetViewUIColor(B_MENU_BACKGROUND_COLOR);
	SetLowUIColor(B_MENU_BACKGROUND_COLOR);
	SetHighUIColor(B_MENU_ITEM_TEXT_COLOR);
	MakeResizable(false);
	SetWordWrap(false);
}


void
InputView::InsertText(const char* text, int32 length, int32 offset, const text_run_array* runs)
{
	// single line
	if (length > 0 && memchr(text, '\n', length) != NULL)
		return;
	BTextView::InsertText(text, length, offset, runs);
	fOwner->QueryChanged();
}


void
InputView::DeleteText(int32 start, int32 finish)
{
	BTextView::DeleteText(start, finish);
	fOwner->QueryChanged();
}


// -------------------------------------------------------------- results

ResultView::ResultView(LauncherWindow* owner)
	:
	BView(BRect(0, 0, kWidth - 1, 100), "results", B_FOLLOW_ALL, B_WILL_DRAW),
	fOwner(owner),
	fAll(20),
	fShown(20),
	fRows(NULL),
	fRowCount(0),
	fSelected(0),
	fFilter(-1),
	fSearching(false)
{
	SetViewUIColor(B_MENU_BACKGROUND_COLOR);
}


ResultView::~ResultView()
{
	delete[] fRows;
}


void
ResultView::SetSearching(bool searching)
{
	if (fSearching == searching)
		return;
	fSearching = searching;
	Invalidate();
}


void
ResultView::SetResults(const BObjectList<Result, true>& results, const char* queryText)
{
	fAll.MakeEmpty();
	for (int32 i = 0; i < results.CountItems(); i++) {
		Result* r = results.ItemAt(i);
		Result* copy = new Result(*r);
		copy->icon = r->icon != NULL ? new BBitmap(r->icon) : NULL;
		fAll.AddItem(copy);
	}
	fFooter = "";
	if (queryText[0] != '\0')
		fFooter << "BFS  (name==\"*" << queryText << "*\")";
	Rebuild();
}


void
ResultView::Rebuild()
{
	fShown.MakeEmpty();
	delete[] fRows;
	fRows = new Row[fAll.CountItems() + kGroupCount + 1];
	fRowCount = 0;
	for (int32 g = 0; g < kGroupCount; g++) {
		if (fFilter >= 0 && g != fFilter)
			continue;
		bool any = false;
		int32 count = 0;
		for (int32 i = 0; i < fAll.CountItems(); i++) {
			Result* r = fAll.ItemAt(i);
			if (r->group != g || count >= kMaxPerGroup)
				continue;
			if (!any) {
				fRows[fRowCount].header = true;
				fRows[fRowCount].group = (Group)g;
				fRows[fRowCount++].result = -1;
				any = true;
			}
			fShown.AddItem(r);
			fRows[fRowCount].header = false;
			fRows[fRowCount].group = (Group)g;
			fRows[fRowCount++].result = fShown.CountItems() - 1;
			count++;
		}
	}
	fSelected = 0;
	while (fSelected < fRowCount && fRows[fSelected].header)
		fSelected++;
	if (Window() != NULL && Window()->LockLooper()) {
		Invalidate();
		Window()->UnlockLooper();
	}
}


float
ResultView::PreferredHeight() const
{
	float h = 0;
	for (int32 i = 0; i < fRowCount; i++)
		h += fRows[i].header ? kHeaderHeight : kRowHeight;
	return h + 12;
}


void
ResultView::Draw(BRect update)
{
	rgb_color text = ui_color(B_MENU_ITEM_TEXT_COLOR);
	rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color tile = ui_color(B_CONTROL_BACKGROUND_COLOR);
	BFont small(be_plain_font);
	small.SetSize(11);
	BFont title(be_plain_font);
	title.SetSize(14);
	BFont sub(be_plain_font);
	sub.SetSize(12);
	font_height fh;

	float y = 6;
	for (int32 i = 0; i < fRowCount; i++) {
		if (fRows[i].header) {
			SetHighColor(dim);
			SetFont(&small);
			DrawString(kGroupTitles[fRows[i].group], BPoint(22, y + 15));
			y += kHeaderHeight;
			continue;
		}
		Result* r = fShown.ItemAt(fRows[i].result);
		BRect row(0, y, Bounds().right, y + kRowHeight - 1);
		if (i == fSelected) {
			SetHighUIColor(B_MENU_SELECTED_BACKGROUND_COLOR);
			FillRect(row);
			SetHighColor(accent);
			FillRect(BRect(0, row.top, 2, row.bottom));
		}
		// icon on a neutral tile
		BRect tileRect(22, y + 5, 22 + 39, y + 44);
		SetHighColor(tile);
		FillRect(tileRect);
		if (r->icon != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(r->icon, BPoint(tileRect.left + 4, tileRect.top + 4));
			SetDrawingMode(B_OP_COPY);
		} else {
			SetHighColor(text);
			SetFont(&title);
			BString letter;
			letter << r->title.ByteAt(0);
			letter.ToUpper();
			DrawString(letter.String(), BPoint(tileRect.left + 14, tileRect.top + 26));
		}
		SetHighColor(text);
		SetFont(&title);
		BString t(r->title);
		TruncateString(&t, B_TRUNCATE_END, row.Width() - 160);
		DrawString(t.String(), BPoint(74, y + 21));
		SetHighColor(dim);
		SetFont(&sub);
		BString s(r->subtitle);
		TruncateString(&s, B_TRUNCATE_END, row.Width() - 160);
		DrawString(s.String(), BPoint(74, y + 39));
		if (i == fSelected) {
			SetFont(&small);
			SetHighColor(dim);
			DrawString("open", BPoint(row.right - 52, y + 28));
		}
		y += kRowHeight;
	}
	if (fRowCount == 0) {
		SetHighColor(dim);
		SetFont(&sub);
		DrawString(
			fSearching ? "Searching\xE2\x80\xA6" : "Type to search apps, mail, people and files.",
			BPoint(22, 30));
	} else if (fSearching) {
		// results of the earlier text are still shown while the new search runs
		SetHighColor(dim);
		SetFont(&small);
		DrawString("Searching\xE2\x80\xA6", BPoint(Bounds().right - 90, 15));
	}
	(void)fh;
}


BRect
ResultView::RowRect(int32 index, int32*) const
{
	float y = 6;
	for (int32 i = 0; i < index; i++)
		y += fRows[i].header ? kHeaderHeight : kRowHeight;
	return BRect(0, y, Bounds().right, y + (fRows[index].header ? kHeaderHeight : kRowHeight) - 1);
}


void
ResultView::MouseMoved(BPoint where, uint32, const BMessage*)
{
	for (int32 i = 0; i < fRowCount; i++) {
		if (!fRows[i].header && RowRect(i, NULL).Contains(where)) {
			if (i != fSelected) {
				fSelected = i;
				Invalidate();
			}
			return;
		}
	}
}


void
ResultView::MouseDown(BPoint where)
{
	for (int32 i = 0; i < fRowCount; i++) {
		if (!fRows[i].header && RowRect(i, NULL).Contains(where)) {
			fSelected = i;
			OpenSelected();
			return;
		}
	}
}


void
ResultView::Move(int32 delta)
{
	if (fRowCount == 0)
		return;
	int32 i = fSelected;
	do {
		i += delta;
		if (i < 0 || i >= fRowCount)
			return;
	} while (fRows[i].header);
	fSelected = i;
	Invalidate();
}


void
ResultView::SelectNextGroup()
{
	if (fRowCount == 0)
		return;
	Group current = fRows[fSelected].group;
	for (int32 i = fSelected + 1; i < fRowCount; i++) {
		if (!fRows[i].header && fRows[i].group != current) {
			fSelected = i;
			Invalidate();
			return;
		}
	}
	fSelected = 0;
	while (fSelected < fRowCount && fRows[fSelected].header)
		fSelected++;
	Invalidate();
}


void
ResultView::OpenSelected()
{
	if (fSelected < 0 || fSelected >= fRowCount || fRows[fSelected].header)
		return;
	Result* r = fShown.ItemAt(fRows[fSelected].result);
	if (r == NULL)
		return;
	fOwner->Close();
	if (r->action >= 0) {
		const Action& a = kActions[r->action];
		if (a.signature != NULL)
			be_roster->Launch(a.signature);
		else if (strcmp(a.path, "restart") == 0)
			system("shutdown -r &");
		else if (strcmp(a.path, "shutdown") == 0)
			system("shutdown &");
		else {
			entry_ref ref;
			if (get_ref_for_path(a.path, &ref) == B_OK)
				be_roster->Launch(&ref);
		}
		return;
	}
	be_roster->Launch(&r->ref);
}


// --------------------------------------------------------------- window

LauncherWindow::LauncherWindow()
	:
	BWindow(BRect(0, 0, kWidth - 1, 200), "Nocturne Launcher", B_NO_BORDER_WINDOW_LOOK,
		B_FLOATING_ALL_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS,
		B_ALL_WORKSPACES),
	fSettings("launcher"),
	fResultList(20),
	fSearchTimer(NULL),
	fSearching(false),
	fSearchWanted(false),
	fLatestGeneration(0)
{
	fSettings.Load();
	for (int32 i = 0; i < kGroupCount; i++)
		fLiveQuery[i] = NULL;

	BView* back = new BView(Bounds(), "back", B_FOLLOW_ALL, B_WILL_DRAW);
	back->SetViewUIColor(B_MENU_BACKGROUND_COLOR);
	AddChild(back);

	// 4px accent bar, search icon, input line, hairline
	BView* bar = new BView(BRect(0, 0, kWidth - 1, 3), "bar", B_FOLLOW_LEFT_RIGHT, B_WILL_DRAW);
	bar->SetViewUIColor(B_CONTROL_HIGHLIGHT_COLOR);
	back->AddChild(bar);

	fInput = new InputView(BRect(52, 4 + 18, kWidth - 24, 4 + 18 + 30), this);
	back->AddChild(fInput);

	fResults = new ResultView(this);
	fResults->MoveTo(0, 4 + kInputHeight);
	back->AddChild(fResults);

	CenterOnScreen();
	MoveTo(Frame().left, 120);
}


void
LauncherWindow::Toggle()
{
	if (IsHidden()) {
		fSettings.Load();
		fInput->SetText("");
		_ClearResults();
		fResults->SetResults(fResultList, "");
		ResizeTo(kWidth - 1, 4 + kInputHeight + 70);
		CenterOnScreen();
		MoveTo(Frame().left, 120);
		Show();
		Activate();
		fInput->MakeFocus(true);
	} else
		Hide();
}


void
LauncherWindow::WindowActivated(bool active)
{
	if (getenv("NOCTURNE_DEBUG"))
		fprintf(stderr, "activated %d hidden %d\n", active, IsHidden());
	if (!active && !IsHidden())
		Hide();
}


void
LauncherWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	if (getenv("NOCTURNE_DEBUG"))
		fprintf(stderr, "msg %.4s\n", reinterpret_cast<char*>(&message->what));
	if (message->what == B_KEY_DOWN) {
		const char* bytes;
		if (message->FindString("bytes", &bytes) == B_OK) {
			switch (bytes[0]) {
			case B_ESCAPE:
				Hide();
				return;
			case B_DOWN_ARROW:
				fResults->Move(1);
				return;
			case B_UP_ARROW:
				fResults->Move(-1);
				return;
			case B_TAB:
				fResults->SelectNextGroup();
				return;
			case B_ENTER:
				fResults->OpenSelected();
				return;
			}
		}
	}
	BWindow::DispatchMessage(message, handler);
}


void
LauncherWindow::QueryChanged()
{
	PostMessage(kMsgQueryChanged);
}


void
LauncherWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
	case kMsgQueryChanged:
		_TextChanged();
		break;
	case kMsgStartSearch:
	case kMsgQueryUpdate:
		_StartSearch();
		break;
	case kMsgSearchDone:
		_SearchDone(message);
		break;
	case B_QUERY_UPDATE:
		// a file matching a live query was created or removed
		PostMessage(kMsgQueryUpdate);
		break;
	default:
		BWindow::MessageReceived(message);
	}
}


void
LauncherWindow::_ClearResults()
{
	fResultList.MakeEmpty();
	for (int32 i = 0; i < kGroupCount; i++) {
		delete fLiveQuery[i];
		fLiveQuery[i] = NULL;
	}
}


void
LauncherWindow::_TextChanged()
{
	BString text = fInput->Text();
	atomic_add(&fLatestGeneration, 1);
	delete fSearchTimer;
	fSearchTimer = NULL;

	// a single letter matches most of the disk: never search for it
	if (text.CountChars() < kMinQueryLength) {
		fResults->SetSearching(false);
		_ClearResults();
		_ShowResults();
		return;
	}

	fResults->SetSearching(true);

	bigtime_t delay = text.CountChars() == kMinQueryLength ? kShortQueryDelay : kQueryDelay;
	fSearchTimer = new BMessageRunner(BMessenger(this), new BMessage(kMsgStartSearch), delay, 1);
}


void
LauncherWindow::_ShowResults()
{
	BString text = fInput->Text();
	fResults->SetResults(fResultList, text.String());
	float height = fResults->PreferredHeight();
	if (text.Length() == 0 || height < 60)
		height = 60;
	ResizeTo(kWidth - 1,
		4 + kInputHeight + height + (fSettings.GetBool("footer", true) ? kFooterHeight : 0));
	fResults->ResizeTo(kWidth - 1, height);
}


// --------------------------------------------------------------- search thread

struct SearchJob {
	BString text;
	int32 generation;
	int32* latestGeneration;
	BMessenger target;
	bool enabled[kGroupCount];
	bool actionsEnabled;
	BObjectList<Result, false> results;
	BQuery* queries[kGroupCount];

	SearchJob()
		:
		results(20)
	{
		for (int32 i = 0; i < kGroupCount; i++)
			queries[i] = NULL;
	}

	~SearchJob()
	{
		for (int32 i = 0; i < results.CountItems(); i++) {
			delete results.ItemAt(i)->icon;
			delete results.ItemAt(i);
		}
		for (int32 i = 0; i < kGroupCount; i++)
			delete queries[i];
	}

	bool
	IsCancelled() const
	{
		return atomic_get(latestGeneration) != generation;
	}
};


static BString
EscapeQuery(const char* text)
{
	BString escaped;
	for (const char* p = text; *p != '\0'; p++) {
		if (*p == '"' || *p == '\\')
			escaped << '\\';
		escaped << *p;
	}
	return escaped;
}


static void
AddQueryResults(SearchJob* job, Group group, const char* predicate, int32 maxResults)
{
	if (!job->enabled[group])
		return;
	BVolume boot;
	BVolumeRoster().GetBootVolume(&boot);
	BQuery* query = new BQuery();
	query->SetVolume(&boot);
	query->SetPredicate(predicate);
	query->SetTarget(job->target); // live: B_QUERY_UPDATE reaches the window
	if (query->Fetch() != B_OK) {
		delete query;
		return;
	}
	job->queries[group] = query;
	entry_ref ref;
	int32 count = 0;
	int32 scanned = 0;
	while (count < maxResults && scanned++ < kMaxScannedPerGroup && !job->IsCancelled()
		&& query->GetNextRef(&ref) == B_OK) {
		BPath path(&ref);
		// skip the trash and the raw contents of packages: packagefs shows each packaged
		// file twice, at its place in /boot/system and again under /boot/system/packages
		if (strstr(path.Path(), "/Trash/") != NULL
			|| strncmp(path.Path(), "/boot/system/packages/", 22) == 0)
			continue;
		BNode node(&ref);
		Result* result = new Result;
		result->group = group;
		result->action = -1;
		result->ref = ref;
		result->title = ref.name;
		result->icon = IconFor(ref);
		BString subtitle;
		if (group == kMail) {
			BString from;
			BString subject;
			node.ReadAttrString("MAIL:from", &from);
			node.ReadAttrString("MAIL:subject", &subject);
			if (subject.Length() > 0)
				result->title = subject;
			subtitle = from;
		} else if (group == kPeople) {
			BString email;
			node.ReadAttrString("META:email", &email);
			BString name;
			if (node.ReadAttrString("META:name", &name) == B_OK && name.Length() > 0)
				result->title = name;
			subtitle = "People file";
			if (email.Length() > 0)
				subtitle << " \xC2\xB7 " << email;
		} else {
			BPath parent;
			path.GetParent(&parent);
			subtitle = parent.Path();
		}
		result->subtitle = subtitle;
		job->results.AddItem(result);
		count++;
	}
}


static int32
SearchThread(void* data)
{
	SearchJob* job = static_cast<SearchJob*>(data);
	BString escaped = EscapeQuery(job->text.String());
	BString predicate;

	// apps
	predicate << "(name==\"*" << escaped
			  << "*\")&&(BEOS:TYPE==\"application/x-vnd.Be-elfexecutable\")";
	AddQueryResults(job, kApps, predicate.String(), kMaxPerGroup);
	// mail
	predicate = "";
	predicate << "((MAIL:subject==\"*" << escaped << "*\")||(MAIL:from==\"*" << escaped << "*\"))";
	if (!job->IsCancelled())
		AddQueryResults(job, kMail, predicate.String(), kMaxPerGroup);
	// people
	predicate = "";
	predicate << "((META:name==\"*" << escaped << "*\")||(META:email==\"*" << escaped << "*\"))";
	if (!job->IsCancelled())
		AddQueryResults(job, kPeople, predicate.String(), kMaxPerGroup);
	// files by name (apps and mail are already in their groups)
	predicate = "";
	predicate << "(name==\"*" << escaped
			  << "*\")&&(BEOS:TYPE!=\"application/x-vnd.Be-elfexecutable\")"
				 "&&(BEOS:TYPE!=\"text/x-email\")";
	if (!job->IsCancelled())
		AddQueryResults(job, kFiles, predicate.String(), kMaxPerGroup);

	// actions
	if (job->actionsEnabled && !job->IsCancelled()) {
		for (int32 i = 0; i < kActionCount; i++) {
			BString title(kActions[i].title);
			if (title.IFindFirst(job->text) < 0
				&& BString(kActions[i].subtitle).IFindFirst(job->text) < 0)
				continue;
			Result* result = new Result;
			result->group = kActionGroup;
			result->action = i;
			result->title = kActions[i].title;
			result->subtitle = kActions[i].subtitle;
			result->icon = IconForAction(kActions[i]);
			job->results.AddItem(result);
		}
	}

	BMessage done(kMsgSearchDone);
	done.AddPointer("job", job);
	if (job->target.SendMessage(&done) != B_OK)
		delete job;
	return 0;
}


void
LauncherWindow::_StartSearch()
{
	delete fSearchTimer;
	fSearchTimer = NULL;
	BString text = fInput->Text();
	if (text.CountChars() < kMinQueryLength)
		return;

	// one search at a time: a newer one starts when the running one is done
	if (fSearching) {
		fSearchWanted = true;
		return;
	}

	SearchJob* job = new SearchJob();
	job->text = text;
	job->generation = atomic_get(&fLatestGeneration);
	job->latestGeneration = &fLatestGeneration;
	job->target = BMessenger(this);
	for (int32 i = 0; i < kGroupCount; i++)
		job->enabled[i] = fSettings.GetBool(kGroupKeys[i], true);
	job->actionsEnabled = fSettings.GetBool("actions", true);

	thread_id thread = spawn_thread(SearchThread, "nocturne search", B_NORMAL_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete job;
		return;
	}
	fSearching = true;
}


void
LauncherWindow::_SearchDone(BMessage* message)
{
	SearchJob* job = NULL;
	if (message->FindPointer("job", reinterpret_cast<void**>(&job)) != B_OK || job == NULL)
		return;
	fSearching = false;

	bool current = job->generation == atomic_get(&fLatestGeneration) && !fSearchWanted;
	if (current) {
		_ClearResults();
		for (int32 i = 0; i < job->results.CountItems(); i++)
			fResultList.AddItem(job->results.ItemAt(i));
		job->results.MakeEmpty();
		for (int32 i = 0; i < kGroupCount; i++) {
			fLiveQuery[i] = job->queries[i];
			job->queries[i] = NULL;
		}
		fResults->SetSearching(false);
		_ShowResults();
	}
	delete job;

	if (fSearchWanted || !current) {
		fSearchWanted = false;
		// the text changed while searching; search the latest text unless a timer is waiting
		if (fSearchTimer == NULL)
			_StartSearch();
	}
}


class LauncherApp : public BApplication {
public:
	LauncherApp()
		:
		BApplication(kSignature),
		fWindow(NULL),
		fHidden(false)
	{
	}

	// The window only hides when it is closed. A quit request for the application itself, from
	// Nocturne Settings or the uninstaller, really quits it.
	virtual bool
	QuitRequested()
	{
		return true;
	}

	virtual void
	ArgvReceived(int argc, char** argv)
	{
		// --hidden: start in the background (used at login)
		for (int32 i = 1; i < argc; i++)
			if (strcmp(argv[i], "--hidden") == 0) {
				fHidden = true;
				return;
			}
		_Toggle();
	}

	virtual void
	ReadyToRun()
	{
		fWindow = new LauncherWindow();
		fWindow->Show(); // starts the window thread, visible
		if (fWindow->Lock()) {
			fWindow->Toggle(); // hides it...
			if (!fHidden)
				fWindow->Toggle(); // ...and shows it again, fresh
			fWindow->Unlock();
		}
	}

	virtual void
	RefsReceived(BMessage*)
	{
		_Toggle();
	}

	virtual void
	MessageReceived(BMessage* m)
	{
		if (m->what == 'togl')
			_Toggle();
		else
			BApplication::MessageReceived(m);
	}

private:
	void
	_Toggle()
	{
		if (fWindow != NULL && fWindow->Lock()) {
			fWindow->Toggle();
			fWindow->Unlock();
		}
	}

	LauncherWindow* fWindow;
	bool fHidden;
};


int
main()
{
	// One instance: a second run only shows or hides the first.
	if (be_roster == NULL) {
		BApplication probe(kSignature);
	}
	BMessenger running(kSignature);
	if (running.IsValid()) {
		running.SendMessage('togl');
		return 0;
	}
	LauncherApp app;
	app.Run();
	return 0;
}
