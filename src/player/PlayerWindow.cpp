/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PlayerWindow.h"

#include <algorithm>
#include <string.h>
#include <vector>

#include <Application.h>
#include <Button.h>
#include <FindDirectory.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <LayoutBuilder.h>
#include <ListItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <OS.h>
#include <Path.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <TranslationUtils.h>
#include <View.h>
#include <Window.h>

#include "CoverJob.h"
#include "DividerView.h"
#include "GroupItem.h"
#include "NocturneDrawing.h"
#include "NocturneScreenFit.h"
#include "ScanJob.h"
#include "SongItem.h"


using namespace Nocturne;


PlayerWindow::PlayerWindow()
	:
	BWindow(BRect(100, 100, 100 + 860, 100 + 580), "Nocturne Player", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fSettings("player"),
	fEngine(BMessenger(this)),
	fTab(kTabSongs),
	fFilterKind(kGroupAlbum),
	fHasFilter(false),
	fQueuePosition(-1),
	fCurrent(-1),
	fCoverToken(0),
	fRunner(NULL),
	fMeterRunner(NULL),
	fScanned(false),
	fCoversOnline(true),
	fVolumeFraction(0.7f)
{
	fSettings.Load();
	fCoversOnline = fSettings.GetBool("covers", true);

	fTabs = new TabStrip();
	fClearFilter = new BButton("clear filter", "", new BMessage(kMsgClearFilter));
	fClearFilter->Hide();

	fSearch = new BTextControl("search", NULL, "", new BMessage(kMsgSearch));
	fSearch->SetModificationMessage(new BMessage(kMsgSearch));
	fSearch->SetExplicitMinSize(BSize(160, 26));
	fSearch->SetExplicitMaxSize(BSize(240, 26));

	fSongs = new SongListView();
	fSongs->SetInvocationMessage(new BMessage(kMsgPlayRow));
	fSongs->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	BScrollView* songScroll = new BScrollView("song scroll", fSongs, 0, false, true,
		B_NO_BORDER);

	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	fCover = new CoverView();
	fCover->SetOnline(fCoversOnline);
	fNowPlaying = new BStringView("now playing", "NOW PLAYING");
	fNowPlaying->SetHighColor(MixColor(text, panel, 40));
	BFont titleFont(be_bold_font);
	titleFont.SetSize(be_bold_font->Size() + 3);
	fTitle = new BStringView("title", "Nothing playing");
	fTitle->SetFont(&titleFont);
	fArtist = new BStringView("artist", "");
	fAlbum = new BStringView("album", "");
	fAlbum->SetHighColor(MixColor(text, panel, 40));
	fInfo = new BStringView("info", "");
	fInfo->SetHighColor(MixColor(text, panel, 40));
	BStringView* lines[] = {fNowPlaying, fTitle, fArtist, fAlbum, fInfo};
	for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++) {
		lines[i]->SetTruncation(B_TRUNCATE_END);
		lines[i]->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));
		lines[i]->SetExplicitMaxSize(BSize(kCoverSize, B_SIZE_UNSET));
	}
	fMeterLeft = new VuMeterView("meter left", "L");
	fMeterRight = new VuMeterView("meter right", "R");

	fPrevious = new TransportButton(kButtonPrevious, kMsgPrevious);
	fPlay = new TransportButton(kButtonPlay, kMsgToggle);
	fNext = new TransportButton(kButtonNext, kMsgNext);
	fVolumeBar = new SliderView("volume", kMsgVolume, 90);
	float volume = fSettings.GetInt("volume", 70) / 100.0f;
	fVolumeBar->SetFraction(volume);
	fVolumeFraction = volume;
	fEngine.SetVolume(volume);
	fSeekBar = new SliderView("seek", kMsgSeek, 0);
	fPosition = new BStringView("position", "0:00");
	fRemaining = new BStringView("remaining", "0:00");

	BView* left = new BView("now playing panel", 0);
	left->SetViewColor(panel);
	left->SetExplicitMinSize(BSize(kCoverSize + 24, 0));
	left->SetExplicitMaxSize(BSize(kCoverSize + 24, B_SIZE_UNLIMITED));
	BLayoutBuilder::Group<>(left, B_VERTICAL, 2)
		.SetInsets(12, 12, 12, 10)
		.Add(fCover)
		.AddStrut(10)
		.Add(fNowPlaying)
		.Add(fTitle)
		.Add(fArtist)
		.Add(fAlbum)
		.Add(fInfo)
		.AddGlue()
		.AddStrut(8)
		.AddGroup(B_HORIZONTAL, 8)
			.Add(fMeterLeft)
			.Add(fMeterRight)
		.End()
	.End();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.AddGroup(B_HORIZONTAL, 0)
			.Add(left)
			.Add(new DividerView(true))
			.AddGroup(B_VERTICAL, 0)
				.AddGroup(B_HORIZONTAL, 8)
					.SetInsets(12, 6, 12, 6)
					.Add(fTabs)
					.Add(fClearFilter)
					.AddGlue()
					.Add(fSearch)
				.End()
				.Add(new DividerView(false))
				.Add(songScroll)
			.End()
		.End()
		.Add(new DividerView(false))
		.AddGroup(B_VERTICAL, 2)
			.SetInsets(12, 6, 12, 10)
			.AddGroup(B_HORIZONTAL, 8)
				.Add(fPosition)
				.Add(fSeekBar)
				.Add(fRemaining)
			.End()
			.AddGroup(B_HORIZONTAL, 10)
				.Add(BSpaceLayoutItem::CreateHorizontalStrut(90))
				.AddGlue()
				.Add(fPrevious)
				.Add(fPlay)
				.Add(fNext)
				.AddGlue()
				.Add(fVolumeBar)
			.End()
		.End();

	AddShortcut(B_RIGHT_ARROW, B_COMMAND_KEY, new BMessage(kMsgNext));
	AddShortcut(B_LEFT_ARROW, B_COMMAND_KEY, new BMessage(kMsgPrevious));
	AddShortcut('F', B_COMMAND_KEY, new BMessage('pfnd'));

	ScanJob* job = new ScanJob;
	job->target = BMessenger(this);
	BPath music;
	if (find_directory(B_USER_DIRECTORY, &music) == B_OK) {
		music.Append("Music");
		job->folders.push_back(BString(music.Path()));
	}
	thread_id thread = spawn_thread(ScanThread, "nocturne music", B_LOW_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK)
		delete job;

	fRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgTick), kTickInterval);
	fMeterRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgMeter),
		kMeterInterval);
	CenterOnScreen();

	Nocturne::FitWindowToScreen(this);
}


PlayerWindow::~PlayerWindow()
{
	delete fRunner;
	delete fMeterRunner;
	fEngine.Unload();
}


bool
PlayerWindow::QuitRequested()
{
	fSettings.SetInt("volume", static_cast<int32>(fVolumeFraction * 100));
	fSettings.SetBool("covers", fCoversOnline);
	fSettings.Save();
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
PlayerWindow::_Dispatch(BMessage* message, BHandler* handler)
{
	// Space plays and pauses, unless the search box has the keyboard
	if (message->what == B_KEY_DOWN && CurrentFocus() != fSearch->TextView()) {
		const char* bytes;
		if (message->FindString("bytes", &bytes) == B_OK && bytes[0] == ' ') {
			PostMessage(kMsgToggle);
			return;
		}
	}
	BWindow::DispatchMessage(message, handler);
}


void
PlayerWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgScanned:
			_Scanned(message);
			break;
		case kMsgTab: {
			int32 tab;
			if (message->FindInt32("tab", &tab) == B_OK) {
				fTab = static_cast<ListTab>(tab);
				_Refresh();
			}
			break;
		}
		case kMsgSearch:
			_Refresh();
			break;
		case kMsgClearFilter:
			fHasFilter = false;
			_Refresh();
			break;
		case 'pfnd':
			fSearch->MakeFocus(true);
			break;
		case kMsgPlayRow:
			_Invoke(fSongs->CurrentSelection());
			break;
		case kMsgToggle:
			_Toggle();
			break;
		case kMsgPrevious:
			_Previous();
			break;
		case kMsgNext:
		case kMsgTrackEnded:
			_Advance();
			break;
		case kMsgSeek: {
			float fraction;
			if (message->FindFloat("fraction", &fraction) == B_OK)
				fEngine.Seek(static_cast<bigtime_t>(fraction * fEngine.Duration()));
			break;
		}
		case kMsgVolume: {
			float fraction;
			if (message->FindFloat("fraction", &fraction) == B_OK) {
				fVolumeFraction = fraction;
				fEngine.SetVolume(fraction);
			}
			break;
		}
		case kMsgTick:
			_Tick();
			break;
		case kMsgMeter:
			_MoveMeters();
			break;
		case kMsgCover:
			_CoverFound(message);
			break;
		case kMsgCoverOnline:
			fCoversOnline = !fCoversOnline;
			fCover->SetOnline(fCoversOnline);
			if (fCoversOnline)
				fMissed.clear();
			if (fCurrent >= 0)
				_RequestCover(fTracks[fCurrent]);
			break;
		case kMsgCoverRetry:
			fMissed.clear();
			if (fCurrent >= 0)
				_RequestCover(fTracks[fCurrent]);
			break;
		case B_REFS_RECEIVED: {
			entry_ref ref;
			if (message->FindRef("refs", &ref) == B_OK)
				_PlayFile(BPath(&ref).Path());
			break;
		}
		default:
			BWindow::MessageReceived(message);
	}
}


void
PlayerWindow::_Scanned(BMessage* message)
{
	fScanned = true;
	const char* path;
	for (int32 i = 0; message->FindString("path", i, &path) == B_OK; i++) {
		Track track;
		track.path = path;
		message->FindString("title", i, &track.title);
		message->FindString("artist", i, &track.artist);
		message->FindString("album", i, &track.album);
		message->FindInt32("number", i, &track.number);
		track.duration = 0;
		fTracks.push_back(track);
	}
	SortTracks(fTracks);
	_Refresh();
	for (size_t i = 0; i < fPending.size(); i++)
		_PlayFile(fPending[i].String());
	fPending.clear();
}


void
PlayerWindow::_ClearList()
{
	for (;;) {
		BListItem* item = fSongs->RemoveItem(static_cast<int32>(0));
		if (item == NULL)
			break;
		delete item;
	}
}


void
PlayerWindow::_Refresh()
{
	_ClearList();
	fTabs->SetCurrent(fTab);

	BString needle(fSearch->Text());
	needle.ToLower();
	fShown.clear();

	if (fTab != kTabSongs) {
		GroupKind kind = fTab == kTabAlbums ? kGroupAlbum : kGroupArtist;
		std::vector<Group> groups;
		BuildGroups(fTracks, kind, needle, groups);
		for (size_t i = 0; i < groups.size(); i++) {
			BString detail = GroupDetail(kind, groups[i]);
			fSongs->AddItem(new GroupItem(kind, groups[i].name, detail));
		}
		_ShowFilter();
		return;
	}

	for (size_t i = 0; i < fTracks.size(); i++) {
		const Track& track = fTracks[i];
		if (!TrackShown(track, fHasFilter, fFilterKind, fFilterName, needle))
			continue;
		fShown.push_back(static_cast<int32>(i));
		fSongs->AddItem(new SongItem(&fTracks[i], static_cast<int32>(i),
			static_cast<int32>(fShown.size()) - 1));
	}
	_ShowFilter();
}


void
PlayerWindow::_ShowFilter()
{
	bool show = fHasFilter && fTab == kTabSongs;
	if (show) {
		BString label(fFilterName);
		label << "  \xc3\x97";
		fClearFilter->SetLabel(label.String());
	}
	if (show && fClearFilter->IsHidden())
		fClearFilter->Show();
	else if (!show && !fClearFilter->IsHidden())
		fClearFilter->Hide();
}


void
PlayerWindow::_Invoke(int32 row)
{
	if (fTab == kTabSongs) {
		_PlayRow(row);
		return;
	}
	GroupItem* group = dynamic_cast<GroupItem*>(fSongs->ItemAt(row));
	if (group == NULL)
		return;
	fFilterKind = group->Kind();
	fFilterName = group->Name();
	fHasFilter = true;
	fTab = kTabSongs;
	_Refresh();
}


void
PlayerWindow::_PlayRow(int32 row)
{
	if (row < 0 || row >= static_cast<int32>(fShown.size()))
		return;
	fQueue = fShown;
	fQueuePosition = row;
	_Start(fQueue[row]);
}


void
PlayerWindow::_PlayFile(const char* path)
{
	if (!fScanned) {
		fPending.push_back(BString(path));
		return;
	}
	for (size_t i = 0; i < fTracks.size(); i++) {
		if (fTracks[i].path == path) {
			fQueue.assign(1, static_cast<int32>(i));
			fQueuePosition = 0;
			_Start(static_cast<int32>(i));
			return;
		}
	}
	Track track;
	track.path = path;
	track.title = BPath(path).Leaf();
	track.number = 0;
	track.duration = 0;
	fTracks.push_back(track);
	_Refresh();
	fQueue.assign(1, static_cast<int32>(fTracks.size()) - 1);
	fQueuePosition = 0;
	_Start(fQueue[0]);
}


void
PlayerWindow::_Start(int32 index)
{
	status_t status = fEngine.Load(fTracks[index].path.String());
	if (status != B_OK) {
		// no skipping to the next song: a missing sound device would fail them all
		fCurrent = -1;
		fSongs->SetCurrent(-1, false);
		fPlay->SetPlaying(false);
		fTitle->SetText("Cannot play this file");
		fArtist->SetText(strerror(status));
		fAlbum->SetText("");
		fInfo->SetText("");
		return;
	}
	fCurrent = index;
	const Track& track = fTracks[index];
	fTracks[index].duration = fEngine.Duration();
	fEngine.Play();
	fTitle->SetText(track.title);
	fArtist->SetText(track.artist.Length() > 0 ? track.artist : "Unknown artist");
	fAlbum->SetText(track.album);

	BString info;
	BString extension(BPath(track.path.String()).Leaf());
	int32 dot = extension.FindLast('.');
	if (dot >= 0) {
		extension.Remove(0, dot + 1);
		extension.ToUpper();
		info << extension << "  -  ";
	}
	info << fEngine.FormatText();
	fInfo->SetText(info.String());

	fSongs->SetCurrent(index, true);
	fPlay->SetPlaying(true);
	_RequestCover(track);
	_Tick();
}


void
PlayerWindow::_RequestCover(const Track& track)
{
	BString key(track.artist);
	key << "|" << (track.album.Length() > 0 ? track.album : track.title);

	bool missed = false;
	for (size_t i = 0; i < fMissed.size(); i++)
		missed = missed || fMissed[i] == key;

	CoverJob* job = new CoverJob;
	job->target = BMessenger(this);
	job->artist = track.artist;
	job->album = track.album;
	job->title = track.title;
	BPath folder(track.path.String());
	if (folder.GetParent(&folder) == B_OK)
		job->folder = folder.Path();
	job->key = key;
	job->online = fCoversOnline && !missed;
	job->token = ++fCoverToken;

	fCover->SetBitmap(NULL);
	fCover->SetSearching(true);
	thread_id thread = spawn_thread(CoverThread, "nocturne cover", B_LOW_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete job;
		fCover->SetSearching(false);
	}
}


void
PlayerWindow::_CoverFound(BMessage* message)
{
	int32 token = 0;
	message->FindInt32("token", &token);
	const char* path = NULL;
	bool found = message->FindString("path", &path) == B_OK;

	// a lookup that failed on the net is not tried again for this song in this session
	const char* key;
	bool online = false;
	if (!found && message->FindBool("online", &online) == B_OK && online
		&& message->FindString("key", &key) == B_OK)
		fMissed.push_back(BString(key));

	if (token != fCoverToken)
		return;
	fCover->SetSearching(false);
	if (found)
		fCover->SetBitmap(BTranslationUtils::GetBitmap(path));
}


void
PlayerWindow::_Toggle()
{
	if (!fEngine.IsLoaded()) {
		_PlayRow(fSongs->CurrentSelection() >= 0 ? fSongs->CurrentSelection() : 0);
		return;
	}
	if (fEngine.IsPlaying())
		fEngine.Pause();
	else
		fEngine.Play();
	fPlay->SetPlaying(fEngine.IsPlaying());
	fSongs->SetCurrent(fCurrent, fEngine.IsPlaying());
}


void
PlayerWindow::_Previous()
{
	if (fCurrent < 0)
		return;
	if (fEngine.Position() > kRestartAfter || fQueuePosition <= 0) {
		fEngine.Seek(0);
		return;
	}
	fQueuePosition--;
	_Start(fQueue[fQueuePosition]);
}


void
PlayerWindow::_Advance()
{
	if (fQueuePosition + 1 < static_cast<int32>(fQueue.size())) {
		fQueuePosition++;
		_Start(fQueue[fQueuePosition]);
		return;
	}
	fEngine.Unload();
	fCurrent = -1;
	fCoverToken++;
	fSongs->SetCurrent(-1, false);
	fPlay->SetPlaying(false);
	fTitle->SetText("Nothing playing");
	fArtist->SetText("");
	fAlbum->SetText("");
	fInfo->SetText("");
	fCover->SetBitmap(NULL);
	fCover->SetSearching(false);
	fSeekBar->SetFraction(0);
	fPosition->SetText("0:00");
	fRemaining->SetText("0:00");
}


void
PlayerWindow::_MoveMeters()
{
	float left = 0;
	float right = 0;
	if (fEngine.IsLoaded())
		fEngine.Levels(&left, &right);
	fMeterLeft->Follow(left);
	fMeterRight->Follow(right);
}


void
PlayerWindow::_Tick()
{
	if (!fEngine.IsLoaded())
		return;
	bigtime_t position = fEngine.Position();
	bigtime_t duration = fEngine.Duration();
	if (duration > 0)
		fSeekBar->SetFraction(static_cast<float>(position) / duration);
	fPosition->SetText(FormatTime(position));
	BString remaining("-");
	remaining << FormatTime(std::max<bigtime_t>(0, duration - position));
	fRemaining->SetText(remaining);
	if (fCurrent >= 0 && fSongs->IsPlaying() && fTab == kTabSongs)
		fSongs->Invalidate();
}
