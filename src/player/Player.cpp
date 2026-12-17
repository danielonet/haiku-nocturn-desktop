/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Player: a music player as in design/screens/player-options.html (option A).
// A sidebar with Songs, Albums and Artists, the song list, a search box and a now playing bar
// with the transport buttons, a seek bar and the volume. The library is a live query over the
// music files' attributes; playback goes through the Media Kit (PlayerEngine).

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include <Application.h>
#include <AutoLocker.h>
#include <Bitmap.h>
#include <Directory.h>
#include <FindDirectory.h>
#include <Entry.h>
#include <File.h>
#include <GradientLinear.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <ListItem.h>
#include <ListView.h>
#include <Locker.h>
#include <MediaFile.h>
#include <MediaTrack.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Node.h>
#include <Path.h>
#include <Query.h>
#include <ScrollView.h>
#include <SoundPlayer.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <View.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "NocturneLog.h"
#include "NocturneSettings.h"

using namespace Nocturne;


static const char* kSignature = "application/x-vnd.Nocturne-Player";

static const uint32 kMsgScanned = 'pscn';
static const uint32 kMsgPlayRow = 'pply';
static const uint32 kMsgSide = 'pside';
static const uint32 kMsgSearch = 'psrc';
static const uint32 kMsgToggle = 'ptgl';
static const uint32 kMsgPrevious = 'pprv';
static const uint32 kMsgNext = 'pnxt';
static const uint32 kMsgSeek = 'pskk';
static const uint32 kMsgVolume = 'pvol';
static const uint32 kMsgTick = 'ptck';
static const uint32 kMsgTrackEnded = 'pend';

static const bigtime_t kTickInterval = 250000;
static const bigtime_t kRestartAfter = 3000000;


struct Track {
	BString path;
	BString title;
	BString artist;
	BString album;
	int32 number;
	bigtime_t duration;
};


static BString
FormatTime(bigtime_t time)
{
	int32 seconds = static_cast<int32>(time / 1000000);
	BString text;
	text << seconds / 60 << ":";
	if (seconds % 60 < 10)
		text << "0";
	text << seconds % 60;
	return text;
}


// A color between two others, so the dark palette gets a slightly raised panel and not a
// system tint, which goes grey there.
static rgb_color
Mix(rgb_color from, rgb_color to, int32 percent)
{
	rgb_color color;
	color.red = static_cast<uint8>(from.red + (to.red - from.red) * percent / 100);
	color.green = static_cast<uint8>(from.green + (to.green - from.green) * percent / 100);
	color.blue = static_cast<uint8>(from.blue + (to.blue - from.blue) * percent / 100);
	color.alpha = 255;
	return color;
}


static bool
Contains(const BString& text, const BString& lowerNeedle)
{
	BString lower(text);
	lower.ToLower();
	return lower.FindFirst(lowerNeedle) >= 0;
}


// --------------------------------------------------------------------------- engine

// Decodes one file with the Media Kit and plays it through a BSoundPlayer. The sound player
// calls _PlayBuffer() on its own thread, so every access to the track is under fLock.
class PlayerEngine {
public:
	PlayerEngine(const BMessenger& target)
		:
		fLock("player engine"),
		fTarget(target),
		fFile(NULL),
		fTrack(NULL),
		fPlayer(NULL),
		fFrameSize(8),
		fDuration(0),
		fEnded(false),
		fPlaying(false),
		fVolume(0.7f)
	{
	}

	~PlayerEngine()
	{
		Unload();
	}

	status_t
	Load(const char* path)
	{
		Unload();

		entry_ref ref;
		status_t status = get_ref_for_path(path, &ref);
		if (status != B_OK)
			return status;
		BMediaFile* file = new BMediaFile(&ref);
		status = file->InitCheck();
		BMediaTrack* track = NULL;
		media_format format;
		if (status == B_OK) {
			status = B_ERROR;
			for (int32 i = 0; i < file->CountTracks(); i++) {
				BMediaTrack* candidate = file->TrackAt(i);
				if (candidate == NULL)
					continue;
				memset(&format, 0, sizeof(format));
				format.type = B_MEDIA_RAW_AUDIO;
				format.u.raw_audio = media_raw_audio_format::wildcard;
				format.u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
				format.u.raw_audio.byte_order = B_MEDIA_HOST_ENDIAN;
				if (candidate->DecodedFormat(&format) == B_OK
					&& format.type == B_MEDIA_RAW_AUDIO) {
					track = candidate;
					status = B_OK;
					break;
				}
				file->ReleaseTrack(candidate);
			}
		}
		if (status != B_OK) {
			delete file;
			return status;
		}

		BSoundPlayer* player = new BSoundPlayer(&format.u.raw_audio, "Nocturne Player",
			_PlayBuffer, NULL, this);
		if (player->InitCheck() != B_OK) {
			delete player;
			file->ReleaseTrack(track);
			delete file;
			return B_ERROR;
		}
		player->SetVolume(fVolume);

		AutoLocker<BLocker> locker(fLock);
		fFile = file;
		fTrack = track;
		fFrameSize = format.u.raw_audio.channel_count * sizeof(float);
		fDuration = track->Duration();
		fEnded = false;
		fPlayer = player;
		fPlaying = false;
		return B_OK;
	}

	void
	Unload()
	{
		BSoundPlayer* player;
		BMediaFile* file;
		BMediaTrack* track;
		{
			AutoLocker<BLocker> locker(fLock);
			player = fPlayer;
			file = fFile;
			track = fTrack;
			fPlayer = NULL;
			fFile = NULL;
			fTrack = NULL;
			fPlaying = false;
			fDuration = 0;
		}
		// the sound player thread may wait for the lock, so this runs without it
		if (player != NULL) {
			player->Stop();
			delete player;
		}
		if (file != NULL) {
			if (track != NULL)
				file->ReleaseTrack(track);
			delete file;
		}
	}

	bool
	IsLoaded()
	{
		AutoLocker<BLocker> locker(fLock);
		return fTrack != NULL;
	}

	void
	Play()
	{
		AutoLocker<BLocker> locker(fLock);
		if (fPlayer == NULL)
			return;
		fPlayer->Start();
		fPlayer->SetHasData(true);
		fPlaying = true;
	}

	void
	Pause()
	{
		AutoLocker<BLocker> locker(fLock);
		if (fPlayer == NULL)
			return;
		fPlayer->Stop();
		fPlaying = false;
	}

	bool
	IsPlaying()
	{
		AutoLocker<BLocker> locker(fLock);
		return fPlaying;
	}

	void
	Seek(bigtime_t time)
	{
		AutoLocker<BLocker> locker(fLock);
		if (fTrack == NULL)
			return;
		time = std::max<bigtime_t>(0, std::min(time, fDuration));
		fTrack->SeekToTime(&time);
		fEnded = false;
	}

	bigtime_t
	Position()
	{
		AutoLocker<BLocker> locker(fLock);
		return fTrack != NULL ? fTrack->CurrentTime() : 0;
	}

	bigtime_t
	Duration()
	{
		AutoLocker<BLocker> locker(fLock);
		return fDuration;
	}

	void
	SetVolume(float volume)
	{
		AutoLocker<BLocker> locker(fLock);
		fVolume = volume;
		if (fPlayer != NULL)
			fPlayer->SetVolume(volume);
	}

private:
	static void
	_PlayBuffer(void* cookie, void* buffer, size_t size, const media_raw_audio_format& format)
	{
		static_cast<PlayerEngine*>(cookie)->_Fill(buffer, size);
	}

	void
	_Fill(void* buffer, size_t size)
	{
		AutoLocker<BLocker> locker(fLock);
		memset(buffer, 0, size);
		if (fTrack == NULL || !fPlaying)
			return;

		int64 frames = 0;
		media_header header;
		status_t status = fTrack->ReadFrames(buffer, &frames, &header);
		if ((status != B_OK || frames <= 0) && !fEnded) {
			// the rest of the buffer stays silent
			fEnded = true;
			BMessage message(kMsgTrackEnded);
			fTarget.SendMessage(&message);
		}
	}

	BLocker fLock;
	BMessenger fTarget;
	BMediaFile* fFile;
	BMediaTrack* fTrack;
	BSoundPlayer* fPlayer;
	size_t fFrameSize;
	bigtime_t fDuration;
	bool fEnded;
	bool fPlaying;
	float fVolume;
};


// ---------------------------------------------------------------------------- library

struct ScanJob {
	BMessenger target;
	std::vector<BString> folders;
};


static void
ReadString(BNode& node, const char* name, BString& value)
{
	char buffer[512];
	ssize_t length = node.ReadAttr(name, B_STRING_TYPE, 0, buffer, sizeof(buffer) - 1);
	if (length > 0) {
		buffer[length] = '\0';
		value = buffer;
	}
}


static bool
IsAudioFile(BNode& node, const char* name)
{
	char type[B_MIME_TYPE_LENGTH];
	ssize_t length = node.ReadAttr("BEOS:TYPE", B_MIME_STRING_TYPE, 0, type, sizeof(type) - 1);
	if (length > 0) {
		type[length] = '\0';
		return strncmp(type, "audio/", 6) == 0;
	}
	// a file that was never typed is judged by its extension
	BString file(name);
	file.ToLower();
	static const char* kExtensions[] = {".mp3", ".ogg", ".oga", ".opus", ".flac", ".wav", ".m4a",
		".aac", ".wma"};
	for (size_t i = 0; i < sizeof(kExtensions) / sizeof(kExtensions[0]); i++) {
		if (file.IFindLast(kExtensions[i]) == file.Length() - static_cast<int32>(strlen(kExtensions[i])))
			return true;
	}
	return false;
}


// The queries cannot be used here: Haiku does not index the file type on every system. The
// music folders are walked instead.
static void
ScanFolder(BDirectory& directory, BMessage& found, int32 depth)
{
	entry_ref ref;
	while (directory.GetNextRef(&ref) == B_OK) {
		BEntry entry(&ref, true);
		if (entry.IsDirectory()) {
			BDirectory child(&entry);
			if (depth < 8 && child.InitCheck() == B_OK)
				ScanFolder(child, found, depth + 1);
			continue;
		}
		BNode node(&ref);
		if (node.InitCheck() != B_OK || !IsAudioFile(node, ref.name))
			continue;
		BPath path(&ref);
		if (path.InitCheck() != B_OK)
			continue;

		BString title;
		BString artist;
		BString album;
		ReadString(node, "Media:Title", title);
		ReadString(node, "Media:Artist", artist);
		ReadString(node, "Media:Album", album);
		if (title.Length() == 0)
			ReadString(node, "Audio:Title", title);
		if (artist.Length() == 0)
			ReadString(node, "Audio:Artist", artist);
		if (album.Length() == 0)
			ReadString(node, "Audio:Album", album);
		if (title.Length() == 0)
			title = ref.name;
		int32 number = 0;
		node.ReadAttr("Media:Track", B_INT32_TYPE, 0, &number, sizeof(number));
		found.AddString("path", path.Path());
		found.AddString("title", title);
		found.AddString("artist", artist);
		found.AddString("album", album);
		found.AddInt32("number", number);
	}
}


static int32
ScanThread(void* data)
{
	ScanJob* job = static_cast<ScanJob*>(data);
	BMessage found(kMsgScanned);
	for (size_t i = 0; i < job->folders.size(); i++) {
		BDirectory directory(job->folders[i].String());
		if (directory.InitCheck() == B_OK)
			ScanFolder(directory, found, 0);
	}
	job->target.SendMessage(&found);
	delete job;
	return 0;
}


// ---------------------------------------------------------------------------- list items

class SongListView : public BListView {
public:
	SongListView()
		:
		BListView("songs", B_SINGLE_SELECTION_LIST),
		fCurrent(-1),
		fPlaying(false)
	{
	}

	void
	SetCurrent(int32 track, bool playing)
	{
		fCurrent = track;
		fPlaying = playing;
		Invalidate();
	}

	int32
	CurrentTrack() const
	{
		return fCurrent;
	}

	bool
	IsPlaying() const
	{
		return fPlaying;
	}

	virtual void
	Draw(BRect updateRect)
	{
		BListView::Draw(updateRect);
		if (CountItems() > 0)
			return;
		SetHighColor(Mix(ui_color(B_PANEL_TEXT_COLOR), ui_color(B_PANEL_BACKGROUND_COLOR), 40));
		const char* text = "No music found. Put music files in your Music folder.";
		SetFont(be_plain_font);
		DrawString(text, BPoint(16, 28));
	}

private:
	int32 fCurrent;
	bool fPlaying;
};


class SongItem : public BListItem {
public:
	SongItem(const Track* track, int32 index, int32 row)
		:
		BListItem(),
		fTrack(track),
		fIndex(index),
		fRow(row)
	{
	}

	int32
	TrackIndex() const
	{
		return fIndex;
	}

	virtual void
	DrawItem(BView* owner, BRect frame, bool complete)
	{
		SongListView* list = static_cast<SongListView*>(owner);
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		rgb_color dim = Mix(text, panel, 40);
		bool current = list->CurrentTrack() == fIndex;

		if (IsSelected())
			owner->SetLowColor(Mix(panel, text, 10));
		else
			owner->SetLowColor(panel);
		owner->FillRect(frame, B_SOLID_LOW);

		font_height height;
		owner->GetFontHeight(&height);
		float baseline = frame.top + (frame.Height() - (height.ascent + height.descent)) / 2
			+ height.ascent;

		// the number, or three bars while this song plays
		if (current) {
			owner->SetHighColor(accent);
			for (int32 i = 0; i < 3; i++) {
				float bar = list->IsPlaying() ? 4 + ((fRow + i * 3) % 5) * 2 : 5;
				float left = frame.left + 10 + i * 4;
				owner->FillRect(BRect(left, frame.top + 15 - bar / 2 + 4, left + 2,
					frame.top + 19 + bar / 2));
			}
		} else {
			BString number;
			number << fRow + 1;
			owner->SetHighColor(dim);
			owner->DrawString(number, BPoint(frame.left + 30 - owner->StringWidth(number),
				baseline));
		}

		float durationWidth = 52;
		float artistLeft = frame.right - durationWidth - 190;
		BString title(fTrack->title);
		owner->TruncateString(&title, B_TRUNCATE_END, artistLeft - (frame.left + 44) - 8);
		owner->SetHighColor(text);
		owner->DrawString(title, BPoint(frame.left + 44, baseline));

		BString artist(fTrack->artist);
		owner->TruncateString(&artist, B_TRUNCATE_END, 180);
		owner->SetHighColor(dim);
		owner->DrawString(artist, BPoint(artistLeft, baseline));

		if (fTrack->duration > 0) {
			BString duration = FormatTime(fTrack->duration);
			owner->DrawString(duration, BPoint(frame.right - 12 - owner->StringWidth(duration),
				baseline));
		}
	}

	virtual void
	Update(BView* owner, const BFont* font)
	{
		BListItem::Update(owner, font);
		SetHeight(30);
	}

private:
	const Track* fTrack;
	int32 fIndex;
	int32 fRow;
};


enum SideKind {
	kSideSongs,
	kSideHeading,
	kSideAlbum,
	kSideArtist
};


class SideItem : public BListItem {
public:
	SideItem(SideKind kind, const BString& name)
		:
		BListItem(),
		fKind(kind),
		fName(name)
	{
		SetEnabled(kind != kSideHeading);
	}

	SideKind
	Kind() const
	{
		return fKind;
	}

	const BString&
	Name() const
	{
		return fName;
	}

	virtual void
	DrawItem(BView* owner, BRect frame, bool complete)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		if (IsSelected())
			owner->SetLowColor(Mix(panel, text, 10));
		else
			owner->SetLowColor(panel);
		owner->FillRect(frame, B_SOLID_LOW);

		font_height height;
		owner->GetFontHeight(&height);
		float baseline = frame.top + (frame.Height() - (height.ascent + height.descent)) / 2
			+ height.ascent;
		BString name(fName);
		if (fKind == kSideHeading) {
			name.ToUpper();
			owner->SetHighColor(Mix(text, panel, 40));
			owner->DrawString(name, BPoint(frame.left + 12, baseline + 4));
			return;
		}
		owner->TruncateString(&name, B_TRUNCATE_END, frame.Width() - 24);
		owner->SetHighColor(IsSelected() ? text : Mix(text, panel, 25));
		owner->DrawString(name, BPoint(frame.left + 12, baseline));
	}

	virtual void
	Update(BView* owner, const BFont* font)
	{
		BListItem::Update(owner, font);
		SetHeight(fKind == kSideHeading ? 34 : 28);
	}

private:
	SideKind fKind;
	BString fName;
};


// ----------------------------------------------------------------------------- controls

// A thin bar with a knob: the seek bar and the volume. It sends its message with a "fraction"
// when the knob is released or the bar is clicked, and a "live" copy while it is dragged.
class SliderView : public BView {
public:
	SliderView(const char* name, uint32 what, float width)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fWhat(what),
		fWidth(width),
		fFraction(0),
		fDragging(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual BSize
	MinSize()
	{
		return BSize(fWidth, 18);
	}

	virtual BSize
	MaxSize()
	{
		return BSize(fWidth > 0 ? fWidth : B_SIZE_UNLIMITED, 18);
	}

	void
	SetFraction(float fraction)
	{
		if (fDragging)
			return;
		fFraction = std::max(0.0f, std::min(1.0f, fraction));
		Invalidate();
	}

	virtual void
	Draw(BRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		SetHighColor(panel);
		FillRect(Bounds());
		BRect bounds = Bounds();
		float middle = floorf(bounds.Height() / 2);
		float left = bounds.left + 6;
		float right = bounds.right - 6;
		SetHighColor(Mix(panel, text, 22));
		FillRect(BRect(left, middle - 2, right, middle + 1));
		float knob = left + (right - left) * fFraction;
		SetHighColor(accent);
		FillRect(BRect(left, middle - 2, knob, middle + 1));
		SetHighColor(text);
		SetDrawingMode(B_OP_ALPHA);
		FillEllipse(BPoint(knob, middle - 0.5f), 5, 5);
		SetDrawingMode(B_OP_COPY);
	}

	virtual void
	MouseDown(BPoint where)
	{
		fDragging = true;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		_Move(where, false);
	}

	virtual void
	MouseMoved(BPoint where, uint32, const BMessage*)
	{
		if (fDragging)
			_Move(where, false);
	}

	virtual void
	MouseUp(BPoint where)
	{
		if (!fDragging)
			return;
		_Move(where, true);
		fDragging = false;
	}

private:
	void
	_Move(BPoint where, bool release)
	{
		BRect bounds = Bounds();
		float left = bounds.left + 6;
		float right = bounds.right - 6;
		fFraction = std::max(0.0f, std::min(1.0f, (where.x - left) / (right - left)));
		Invalidate();
		// the volume changes while it is dragged; the seek waits for the release
		if (release || fWhat == kMsgVolume) {
			BMessage message(fWhat);
			message.AddFloat("fraction", fFraction);
			Window()->PostMessage(&message);
		}
	}

	uint32 fWhat;
	float fWidth;
	float fFraction;
	bool fDragging;
};


enum ButtonKind {
	kButtonPrevious,
	kButtonPlay,
	kButtonNext
};


class TransportButton : public BView {
public:
	TransportButton(ButtonKind kind, uint32 what)
		:
		BView("transport", B_WILL_DRAW),
		fKind(kind),
		fWhat(what),
		fPlaying(false),
		fDown(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual BSize
	MinSize()
	{
		float size = fKind == kButtonPlay ? 44 : 34;
		return BSize(size, size);
	}

	virtual BSize
	MaxSize()
	{
		return MinSize();
	}

	void
	SetPlaying(bool playing)
	{
		if (playing != fPlaying) {
			fPlaying = playing;
			Invalidate();
		}
	}

	virtual void
	Draw(BRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color background = panel;
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		SetHighColor(background);
		FillRect(Bounds());
		BRect bounds = Bounds();
		BPoint center((bounds.left + bounds.right) / 2, (bounds.top + bounds.bottom) / 2);
		SetDrawingMode(B_OP_ALPHA);
		if (fKind == kButtonPlay) {
			SetHighColor(fDown ? Mix(accent, panel, 30) : accent);
			FillEllipse(center, 20, 20);
			SetHighColor(panel);
			if (fPlaying) {
				FillRect(BRect(center.x - 6, center.y - 7, center.x - 2, center.y + 7));
				FillRect(BRect(center.x + 2, center.y - 7, center.x + 6, center.y + 7));
			} else {
				FillTriangle(BPoint(center.x - 5, center.y - 8),
					BPoint(center.x - 5, center.y + 8), BPoint(center.x + 8, center.y));
			}
		} else {
			SetHighColor(fDown ? accent : text);
			float direction = fKind == kButtonNext ? 1 : -1;
			FillTriangle(BPoint(center.x - 6 * direction, center.y - 6),
				BPoint(center.x - 6 * direction, center.y + 6),
				BPoint(center.x + 3 * direction, center.y));
			FillRect(BRect(center.x + 4 * direction - 1, center.y - 6, center.x + 4 * direction + 1,
				center.y + 6));
		}
		SetDrawingMode(B_OP_COPY);
	}

	virtual void
	MouseDown(BPoint)
	{
		fDown = true;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		Invalidate();
	}

	virtual void
	MouseUp(BPoint where)
	{
		bool click = fDown && Bounds().Contains(where);
		fDown = false;
		Invalidate();
		if (click)
			Window()->PostMessage(fWhat);
	}

private:
	ButtonKind fKind;
	uint32 fWhat;
	bool fPlaying;
	bool fDown;
};


class CoverView : public BView {
public:
	CoverView()
		:
		BView("cover", B_WILL_DRAW)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual BSize
	MinSize()
	{
		return BSize(40, 40);
	}

	virtual BSize
	MaxSize()
	{
		return BSize(40, 40);
	}

	virtual void
	Draw(BRect)
	{
		SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		FillRect(Bounds());
		BRect bounds = Bounds();
		BGradientLinear gradient(bounds.LeftTop(), bounds.RightBottom());
		gradient.AddColor(make_color(0x3b, 0x2a, 0x63), 0);
		gradient.AddColor(ui_color(B_CONTROL_HIGHLIGHT_COLOR), 255);
		SetDrawingMode(B_OP_ALPHA);
		FillRoundRect(bounds, 6, 6, gradient);
		// the placeholder: a note's head and stem
		SetHighColor(make_color(0x14, 0x16, 0x1b, 150));
		FillEllipse(BPoint(15, 28), 5, 4);
		FillRect(BRect(18.5f, 10, 20.5f, 28));
		FillRect(BRect(18.5f, 10, 27, 13));
		SetDrawingMode(B_OP_COPY);
	}
};


// ------------------------------------------------------------------------------ window

class PlayerWindow : public BWindow {
public:
	PlayerWindow()
		:
		BWindow(BRect(100, 100, 100 + 700, 100 + 440), "Nocturne Player", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
		fSettings("player"),
		fEngine(BMessenger(this)),
		fQueuePosition(-1),
		fCurrent(-1),
		fRunner(NULL),
		fScanned(false),
		fVolumeFraction(0.7f)
	{
		fSettings.Load();

		fSide = new BListView("side", B_SINGLE_SELECTION_LIST);
		fSide->SetSelectionMessage(new BMessage(kMsgSide));
		fSide->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		BScrollView* sideScroll = new BScrollView("side scroll", fSide, 0, false, false,
			B_NO_BORDER);
		sideScroll->SetExplicitMinSize(BSize(150, 0));
		sideScroll->SetExplicitMaxSize(BSize(150, B_SIZE_UNLIMITED));

		fSearch = new BTextControl("search", NULL, "", new BMessage(kMsgSearch));
		fSearch->SetModificationMessage(new BMessage(kMsgSearch));
		fSearch->SetExplicitMinSize(BSize(0, 26));

		fSongs = new SongListView();
		fSongs->SetInvocationMessage(new BMessage(kMsgPlayRow));
		fSongs->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		BScrollView* songScroll = new BScrollView("song scroll", fSongs, 0, false, true,
			B_NO_BORDER);

		fCover = new CoverView();
		fTitle = new BStringView("title", "Nothing playing");
		fTitle->SetFont(be_bold_font);
		fArtist = new BStringView("artist", "");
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

		BGroupLayout* sideLayout = new BGroupLayout(B_VERTICAL, 0);
		BView* sideBox = new BView("side box", 0);
		sideBox->SetLayout(sideLayout);
		sideBox->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		sideLayout->AddView(sideScroll);

		BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
			.AddGroup(B_HORIZONTAL, 0)
				.Add(sideBox)
				.AddGroup(B_VERTICAL, 0)
					.SetInsets(0)
					.AddGroup(B_HORIZONTAL, 0)
						.SetInsets(12, 8, 12, 8)
						.Add(fSearch)
					.End()
					.Add(songScroll)
				.End()
			.End()
			.AddGroup(B_VERTICAL, 2)
				.SetInsets(12, 6, 12, 8)
				.AddGroup(B_HORIZONTAL, 8)
					.Add(fPosition)
					.Add(fSeekBar)
					.Add(fRemaining)
				.End()
				.AddGroup(B_HORIZONTAL, 10)
					.Add(fCover)
					.AddGroup(B_VERTICAL, 0)
						.Add(fTitle)
						.Add(fArtist)
					.End()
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
		CenterOnScreen();
	}

	virtual
	~PlayerWindow()
	{
		delete fRunner;
		fEngine.Unload();
		_ClearSide();
	}

	virtual bool
	QuitRequested()
	{
		fSettings.SetInt("volume", static_cast<int32>(fVolumeFraction * 100));
		fSettings.Save();
		be_app->PostMessage(B_QUIT_REQUESTED);
		return true;
	}

	NOCTURNE_GUARDED_DISPATCH_TO(_Dispatch, "PlayerWindow")

	void
	_Dispatch(BMessage* message, BHandler* handler)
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

	virtual void
	MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgScanned:
				_Scanned(message);
				break;
			case kMsgSide:
			case kMsgSearch:
				_Refresh();
				break;
			case 'pfnd':
				fSearch->MakeFocus(true);
				break;
			case kMsgPlayRow:
				_PlayRow(fSongs->CurrentSelection());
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

private:
	void
	_Scanned(BMessage* message)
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
		std::sort(fTracks.begin(), fTracks.end(), _TrackBefore);
		_BuildSide();
		for (size_t i = 0; i < fPending.size(); i++)
			_PlayFile(fPending[i].String());
		fPending.clear();
	}

	static bool
	_TrackBefore(const Track& first, const Track& second)
	{
		int result = first.artist.ICompare(second.artist);
		if (result == 0)
			result = first.album.ICompare(second.album);
		if (result == 0 && first.number != second.number)
			return first.number < second.number;
		if (result == 0)
			result = first.title.ICompare(second.title);
		return result < 0;
	}

	void
	_ClearSide()
	{
		for (;;) {
			BListItem* item = fSide->RemoveItem(static_cast<int32>(0));
			if (item == NULL)
				break;
			delete item;
		}
	}

	void
	_BuildSide()
	{
		_ClearSide();
		std::vector<BString> albums;
		std::vector<BString> artists;
		for (size_t i = 0; i < fTracks.size(); i++) {
			_AddUnique(albums, fTracks[i].album);
			_AddUnique(artists, fTracks[i].artist);
		}
		std::sort(albums.begin(), albums.end(), _NameBefore);
		std::sort(artists.begin(), artists.end(), _NameBefore);

		fSide->AddItem(new SideItem(kSideSongs, "Songs"));
		if (!albums.empty()) {
			fSide->AddItem(new SideItem(kSideHeading, "Albums"));
			for (size_t i = 0; i < albums.size(); i++)
				fSide->AddItem(new SideItem(kSideAlbum, albums[i]));
		}
		if (!artists.empty()) {
			fSide->AddItem(new SideItem(kSideHeading, "Artists"));
			for (size_t i = 0; i < artists.size(); i++)
				fSide->AddItem(new SideItem(kSideArtist, artists[i]));
		}
		fSide->Select(0);
	}

	static void
	_AddUnique(std::vector<BString>& names, const BString& name)
	{
		if (name.Length() == 0)
			return;
		for (size_t i = 0; i < names.size(); i++) {
			if (names[i] == name)
				return;
		}
		names.push_back(name);
	}

	static bool
	_NameBefore(const BString& first, const BString& second)
	{
		return first.ICompare(second) < 0;
	}

	// Fills the song list from the sidebar choice and the search box.
	void
	_Refresh()
	{
		for (;;) {
			BListItem* item = fSongs->RemoveItem(static_cast<int32>(0));
			if (item == NULL)
				break;
			delete item;
		}

		SideItem* side = static_cast<SideItem*>(fSide->ItemAt(fSide->CurrentSelection()));
		BString needle(fSearch->Text());
		needle.ToLower();
		fShown.clear();
		for (size_t i = 0; i < fTracks.size(); i++) {
			const Track& track = fTracks[i];
			if (side != NULL && side->Kind() == kSideAlbum && track.album != side->Name())
				continue;
			if (side != NULL && side->Kind() == kSideArtist && track.artist != side->Name())
				continue;
			if (needle.Length() > 0 && !Contains(track.title, needle)
				&& !Contains(track.artist, needle) && !Contains(track.album, needle))
				continue;
			fShown.push_back(static_cast<int32>(i));
			fSongs->AddItem(new SongItem(&fTracks[i], static_cast<int32>(i),
				static_cast<int32>(fShown.size()) - 1));
		}
	}

	void
	_PlayRow(int32 row)
	{
		if (row < 0 || row >= static_cast<int32>(fShown.size()))
			return;
		fQueue = fShown;
		fQueuePosition = row;
		_Start(fQueue[row]);
	}

	void
	_PlayFile(const char* path)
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
		_BuildSide();
		fQueue.assign(1, static_cast<int32>(fTracks.size()) - 1);
		fQueuePosition = 0;
		_Start(fQueue[0]);
	}

	void
	_Start(int32 index)
	{
		status_t status = fEngine.Load(fTracks[index].path.String());
		if (status != B_OK) {
			// no skipping to the next song: a missing sound device would fail them all
			fCurrent = -1;
			fSongs->SetCurrent(-1, false);
			fPlay->SetPlaying(false);
			fTitle->SetText("Cannot play this file");
			fArtist->SetText(strerror(status));
			return;
		}
		fCurrent = index;
		fTracks[index].duration = fEngine.Duration();
		fEngine.Play();
		fTitle->SetText(fTracks[index].title);
		fArtist->SetText(fTracks[index].artist.Length() > 0 ? fTracks[index].artist
			: "Unknown artist");
		fSongs->SetCurrent(index, true);
		fPlay->SetPlaying(true);
		_Tick();
	}

	void
	_Toggle()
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
	_Previous()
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

	// The next song of the queue, or a stop at its end.
	void
	_Advance()
	{
		if (fQueuePosition + 1 < static_cast<int32>(fQueue.size())) {
			fQueuePosition++;
			_Start(fQueue[fQueuePosition]);
			return;
		}
		fEngine.Unload();
		fCurrent = -1;
		fSongs->SetCurrent(-1, false);
		fPlay->SetPlaying(false);
		fTitle->SetText("Nothing playing");
		fArtist->SetText("");
		fSeekBar->SetFraction(0);
		fPosition->SetText("0:00");
		fRemaining->SetText("0:00");
	}

	void
	_Tick()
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
		if (fCurrent >= 0 && fSongs->IsPlaying())
			fSongs->Invalidate();
	}

	Settings fSettings;
	PlayerEngine fEngine;
	BListView* fSide;
	BTextControl* fSearch;
	SongListView* fSongs;
	CoverView* fCover;
	BStringView* fTitle;
	BStringView* fArtist;
	TransportButton* fPrevious;
	TransportButton* fPlay;
	TransportButton* fNext;
	SliderView* fVolumeBar;
	SliderView* fSeekBar;
	BStringView* fPosition;
	BStringView* fRemaining;
	std::vector<Track> fTracks;
	std::vector<int32> fShown;
	std::vector<int32> fQueue;
	std::vector<BString> fPending;
	int32 fQueuePosition;
	int32 fCurrent;
	BMessageRunner* fRunner;
	bool fScanned;
	float fVolumeFraction;
};


class PlayerApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "PlayerApp")
	PlayerApp()
		:
		BApplication(kSignature),
		fWindow(NULL)
	{
	}

	virtual void
	ReadyToRun()
	{
		Nocturne::Log::Info("ready");
		fWindow = new PlayerWindow();
		fWindow->Show();
	}

	virtual void
	RefsReceived(BMessage* message)
	{
		if (fWindow != NULL) {
			fWindow->PostMessage(message);
			fWindow->Activate();
		}
	}

private:
	PlayerWindow* fWindow;
};


int
main()
{
	Nocturne::Log::Start("NocturnePlayer");
	try {
		PlayerApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
