/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Player: a music player built around the album cover (idea 2 of the player concepts,
// design/screens/player-options.html). On the left the cover of the song that plays, found by
// the song's tags in its folder or at a music service, its title, artist and format, and two
// needle gauges that move with the sound. On the right the tabs Songs, Albums and Artists, a
// search box and the list. Below are the seek bar, the transport buttons and the volume. The
// library is a walk over the music folder's attributes; playback goes through the Media Kit
// (PlayerEngine), which also measures the loudness for the gauges.

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include <Application.h>
#include <AutoLocker.h>
#include <Bitmap.h>
#include <Button.h>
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
#include <MenuItem.h>
#include <MediaFile.h>
#include <MediaTrack.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Node.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Query.h>
#include <Region.h>
#include <ScrollView.h>
#include <SoundPlayer.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <TranslationUtils.h>
#include <View.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "NocturneCovers.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"

using namespace Nocturne;


static const char* kSignature = "application/x-vnd.Nocturne-Player";

static const uint32 kMsgScanned = 'pscn';
static const uint32 kMsgPlayRow = 'pply';
static const uint32 kMsgSearch = 'psrc';
static const uint32 kMsgToggle = 'ptgl';
static const uint32 kMsgPrevious = 'pprv';
static const uint32 kMsgNext = 'pnxt';
static const uint32 kMsgSeek = 'pskk';
static const uint32 kMsgVolume = 'pvol';
static const uint32 kMsgTick = 'ptck';
static const uint32 kMsgTrackEnded = 'pend';
static const uint32 kMsgTab = 'ptab';
static const uint32 kMsgClearFilter = 'pclf';
static const uint32 kMsgMeter = 'pmet';
static const uint32 kMsgCover = 'pcvr';
static const uint32 kMsgCoverOnline = 'pcon';
static const uint32 kMsgCoverRetry = 'pcrt';

static const bigtime_t kTickInterval = 250000;
static const bigtime_t kMeterInterval = 40000;
static const bigtime_t kRestartAfter = 3000000;

static const float kCoverSize = 206;

static const int32 kTabCount = 3;
static const float kTabWidth = 84;
static const char* kTabNames[] = {"Songs", "Albums", "Artists"};

// The gauges: 0 VU is a signal of -14 dB (full scale is 0 dB), the scale runs from -20 to +3 VU
// over a sweep of 48 degrees to each side of the middle.
static const float kMeterReferenceDecibel = 14;
static const float kMeterLowest = -20;
static const float kMeterHighest = 3;
static const float kSweep = 0.84f;
static const int32 kArcSteps = 24;
static const int32 kTicks = 10;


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
		fChannels(2),
		fFrameRate(44100),
		fLevelLeft(0),
		fLevelRight(0),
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
		fChannels = std::max<int32>(1, format.u.raw_audio.channel_count);
		fFrameRate = format.u.raw_audio.frame_rate;
		fFrameSize = fChannels * sizeof(float);
		fLevelLeft = 0;
		fLevelRight = 0;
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
		fLevelLeft = 0;
		fLevelRight = 0;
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

	// The loudness (root mean square, 0 to 1) of the last buffer that was played, per channel.
	void
	Levels(float* left, float* right)
	{
		AutoLocker<BLocker> locker(fLock);
		*left = fLevelLeft;
		*right = fLevelRight;
	}

	// The sample rate and the channels of the decoded sound, such as "44.1 kHz  -  Stereo".
	BString
	FormatText()
	{
		AutoLocker<BLocker> locker(fLock);
		char rate[32];
		float kilohertz = fFrameRate / 1000;
		if (fabsf(kilohertz - roundf(kilohertz)) < 0.05f)
			snprintf(rate, sizeof(rate), "%.0f kHz", kilohertz);
		else
			snprintf(rate, sizeof(rate), "%.1f kHz", kilohertz);
		BString text(rate);
		text << "  -  ";
		if (fChannels == 1)
			text << "Mono";
		else if (fChannels == 2)
			text << "Stereo";
		else
			text << fChannels << " channels";
		return text;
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
		if (fTrack == NULL || !fPlaying) {
			fLevelLeft = 0;
			fLevelRight = 0;
			return;
		}

		int64 frames = 0;
		media_header header;
		status_t status = fTrack->ReadFrames(buffer, &frames, &header);
		if (status == B_OK && frames > 0)
			_Measure(static_cast<const float*>(buffer), frames);
		else {
			fLevelLeft = 0;
			fLevelRight = 0;
		}
		if ((status != B_OK || frames <= 0) && !fEnded) {
			// the rest of the buffer stays silent
			fEnded = true;
			BMessage message(kMsgTrackEnded);
			fTarget.SendMessage(&message);
		}
	}

	// The loudness of one buffer for the gauges; a mono song feeds both.
	void
	_Measure(const float* samples, int64 frames)
	{
		double left = 0;
		double right = 0;
		for (int64 i = 0; i < frames; i++) {
			float first = samples[i * fChannels];
			float second = fChannels > 1 ? samples[i * fChannels + 1] : first;
			left += first * first;
			right += second * second;
		}
		fLevelLeft = static_cast<float>(sqrt(left / frames));
		fLevelRight = static_cast<float>(sqrt(right / frames));
	}

	BLocker fLock;
	BMessenger fTarget;
	BMediaFile* fFile;
	BMediaTrack* fTrack;
	BSoundPlayer* fPlayer;
	size_t fFrameSize;
	int32 fChannels;
	float fFrameRate;
	float fLevelLeft;
	float fLevelRight;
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


// A group of songs in the Albums and Artists tabs: the name, and how many songs it holds.
enum GroupKind {
	kGroupAlbum,
	kGroupArtist
};


class GroupItem : public BListItem {
public:
	GroupItem(GroupKind kind, const BString& name, const BString& detail)
		:
		BListItem(),
		fKind(kind),
		fName(name),
		fDetail(detail)
	{
	}

	GroupKind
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

		BString detail(fDetail);
		owner->TruncateString(&detail, B_TRUNCATE_END, 240);
		float detailLeft = frame.right - 12 - owner->StringWidth(detail);
		BString name(fName);
		owner->TruncateString(&name, B_TRUNCATE_END, detailLeft - (frame.left + 16) - 8);
		owner->SetHighColor(text);
		owner->DrawString(name, BPoint(frame.left + 16, baseline));
		owner->SetHighColor(Mix(text, panel, 40));
		owner->DrawString(detail, BPoint(detailLeft, baseline));
	}

	virtual void
	Update(BView* owner, const BFont* font)
	{
		BListItem::Update(owner, font);
		SetHeight(30);
	}

private:
	GroupKind fKind;
	BString fName;
	BString fDetail;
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


// A hairline between two parts of the window.
class DividerView : public BView {
public:
	DividerView(bool vertical)
		:
		BView("divider", B_WILL_DRAW),
		fVertical(vertical)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual BSize
	MinSize()
	{
		return fVertical ? BSize(1, 0) : BSize(0, 1);
	}

	virtual BSize
	MaxSize()
	{
		return fVertical ? BSize(1, B_SIZE_UNLIMITED) : BSize(B_SIZE_UNLIMITED, 1);
	}

	virtual void
	Draw(BRect)
	{
		SetHighColor(Mix(ui_color(B_PANEL_BACKGROUND_COLOR), ui_color(B_PANEL_TEXT_COLOR), 12));
		FillRect(Bounds());
	}

private:
	bool fVertical;
};


// The tabs above the list: Songs, Albums and Artists. The open tab has an amber line under it.
class TabStrip : public BView {
public:
	TabStrip()
		:
		BView("tabs", B_WILL_DRAW),
		fCurrent(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual BSize
	MinSize()
	{
		return BSize(kTabCount * kTabWidth, 30);
	}

	virtual BSize
	MaxSize()
	{
		return MinSize();
	}

	void
	SetCurrent(int32 tab)
	{
		fCurrent = tab;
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

		font_height height;
		GetFontHeight(&height);
		float baseline = (Bounds().Height() - (height.ascent + height.descent)) / 2
			+ height.ascent - 1;
		for (int32 i = 0; i < kTabCount; i++) {
			bool open = i == fCurrent;
			SetFont(open ? be_bold_font : be_plain_font);
			float left = i * kTabWidth;
			SetHighColor(open ? text : Mix(text, panel, 40));
			DrawString(kTabNames[i], BPoint(left + (kTabWidth - StringWidth(kTabNames[i])) / 2,
				baseline));
			if (open) {
				SetHighColor(accent);
				FillRect(BRect(left + 10, Bounds().bottom - 2, left + kTabWidth - 10,
					Bounds().bottom - 1));
			}
		}
		SetFont(be_plain_font);
	}

	virtual void
	MouseDown(BPoint where)
	{
		int32 tab = static_cast<int32>(where.x / kTabWidth);
		if (tab < 0 || tab >= kTabCount || tab == fCurrent)
			return;
		fCurrent = tab;
		Invalidate();
		BMessage message(kMsgTab);
		message.AddInt32("tab", tab);
		Window()->PostMessage(&message);
	}

private:
	int32 fCurrent;
};


// One needle gauge with a cream face, as on a hi-fi deck. The needle follows the loudness of
// the song with the ballistics of a real VU meter: quick up, slow down.
class VuMeterView : public BView {
public:
	VuMeterView(const char* name, const char* channel)
		:
		BView(name, B_WILL_DRAW | B_SUBPIXEL_PRECISE),
		fChannel(channel),
		fNeedle(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual BSize
	MinSize()
	{
		return BSize(80, 70);
	}

	virtual BSize
	MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, 70);
	}

	// The loudness of the last moment of sound as a linear value, 0 for silence.
	void
	Follow(float level)
	{
		float target = 0;
		if (level > 0.00003f) {
			float vu = 20 * log10f(level) + kMeterReferenceDecibel;
			target = (vu - kMeterLowest) / (kMeterHighest - kMeterLowest);
		}
		target = std::max(0.0f, std::min(1.05f, target));
		float rate = target > fNeedle ? 0.45f : 0.09f;
		float next = fNeedle + (target - fNeedle) * rate;
		if (fabsf(next - fNeedle) < 0.0015f && target == 0)
			next = 0;
		if (fabsf(next - fNeedle) > 0.001f) {
			fNeedle = next;
			Invalidate();
		}
	}

	virtual void
	Draw(BRect)
	{
		BRect bounds = Bounds();
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		SetHighColor(panel);
		FillRect(bounds);

		// the face: cream, a little darker toward the bottom, with a thin dark edge
		rgb_color cream = make_color(0xee, 0xe0, 0xb3);
		BRect face = bounds.InsetBySelf(0.5f, 0.5f);
		BGradientLinear gradient(face.LeftTop(), face.LeftBottom());
		gradient.AddColor(Mix(cream, make_color(0xff, 0xff, 0xf0), 55), 0);
		gradient.AddColor(Mix(cream, make_color(0x93, 0x60, 0x0f), 18), 255);
		SetDrawingMode(B_OP_ALPHA);
		FillRoundRect(face, 6, 6, gradient);
		SetHighColor(make_color(0x14, 0x16, 0x1b, 200));
		SetPenSize(1);
		StrokeRoundRect(face, 6, 6);

		// the pivot lies below the face, so the scale is the top of a wide arc
		float width = face.Width();
		BPoint pivot((face.left + face.right) / 2, face.bottom + face.Height() * 0.12f);
		float radius = std::min((width - 16) / (2 * sinf(kSweep)), pivot.y - face.top - 14);
		rgb_color ink = make_color(0x2a, 0x20, 0x10);
		rgb_color red = make_color(0xb8, 0x33, 0x25);
		float redStart = (0 - kMeterLowest) / (kMeterHighest - kMeterLowest);

		// the arc of the scale, the part over 0 VU in red, and its ticks
		for (int32 i = 0; i < kArcSteps; i++) {
			float from = static_cast<float>(i) / kArcSteps;
			float to = static_cast<float>(i + 1) / kArcSteps;
			SetHighColor(from >= redStart - 0.001f ? red : ink);
			SetPenSize(from >= redStart - 0.001f ? 2.4f : 1.2f);
			StrokeLine(_Point(pivot, radius, from), _Point(pivot, radius, to));
		}
		for (int32 i = 0; i <= kTicks; i++) {
			float position = static_cast<float>(i) / kTicks;
			SetHighColor(position >= redStart - 0.001f ? red : ink);
			SetPenSize(1);
			float length = i % 2 == 0 ? 7 : 4;
			StrokeLine(_Point(pivot, radius, position), _Point(pivot, radius - length, position));
		}

		BFont small(be_bold_font);
		small.SetSize(9);
		SetFont(&small);
		SetHighColor(ink);
		SetPenSize(1);
		DrawString("VU", BPoint((face.left + face.right) / 2 - small.StringWidth("VU") / 2,
			face.bottom - 8));
		DrawString(fChannel, BPoint(face.left + 7, face.top + 13));
		SetFont(be_plain_font);

		// the needle, which comes up from under the lower edge of the face
		BRegion clip(face.InsetByCopy(1, 1));
		ConstrainClippingRegion(&clip);
		float position = std::max(0.0f, std::min(1.05f, fNeedle));
		SetHighColor(make_color(0x14, 0x10, 0x08));
		SetPenSize(1.6f);
		StrokeLine(_Point(pivot, 0, position), _Point(pivot, radius + 3, position));
		FillEllipse(BPoint(pivot.x, face.bottom), 8, 6);
		ConstrainClippingRegion(NULL);
		SetDrawingMode(B_OP_COPY);
	}

private:
	// A point on the arc of the scale, from 0 (left end) to 1 (right end).
	static BPoint
	_Point(BPoint pivot, float radius, float position)
	{
		float angle = (position * 2 - 1) * kSweep;
		return BPoint(pivot.x + sinf(angle) * radius, pivot.y - cosf(angle) * radius);
	}

	const char* fChannel;
	float fNeedle;
};


// The album cover of the song that plays, from the song's folder or from a music service (see
// NocturneCovers.h). Without one it shows a placeholder. A right click opens a menu for the
// lookup on the net.
class CoverView : public BView {
public:
	CoverView()
		:
		BView("cover", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fBitmap(NULL),
		fSearching(false),
		fOnline(true)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual
	~CoverView()
	{
		delete fBitmap;
	}

	virtual BSize
	MinSize()
	{
		return BSize(kCoverSize, kCoverSize);
	}

	virtual BSize
	MaxSize()
	{
		return MinSize();
	}

	// Takes the bitmap, or NULL for the placeholder.
	void
	SetBitmap(BBitmap* bitmap)
	{
		delete fBitmap;
		fBitmap = bitmap;
		Invalidate();
	}

	void
	SetSearching(bool searching)
	{
		fSearching = searching;
		Invalidate();
	}

	void
	SetOnline(bool online)
	{
		fOnline = online;
	}

	virtual void
	Draw(BRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		SetHighColor(panel);
		FillRect(Bounds());
		BRect bounds = Bounds().InsetBySelf(0.5f, 0.5f);

		if (fBitmap != NULL) {
			// the picture keeps its proportions inside the square
			BRect source = fBitmap->Bounds();
			float scale = std::min(bounds.Width() / source.Width(),
				bounds.Height() / source.Height());
			BRect target(0, 0, source.Width() * scale, source.Height() * scale);
			target.OffsetTo(bounds.left + (bounds.Width() - target.Width()) / 2,
				bounds.top + (bounds.Height() - target.Height()) / 2);
			DrawBitmap(fBitmap, source, target, B_FILTER_BITMAP_BILINEAR);
			SetHighColor(Mix(panel, text, 25));
			StrokeRect(target);
			return;
		}

		BGradientLinear gradient(bounds.LeftTop(), bounds.RightBottom());
		gradient.AddColor(make_color(0x3b, 0x2a, 0x63), 0);
		gradient.AddColor(ui_color(B_CONTROL_HIGHLIGHT_COLOR), 255);
		SetDrawingMode(B_OP_ALPHA);
		FillRoundRect(bounds, 8, 8, gradient);

		// the placeholder: a note's head and stem
		float middle = bounds.Width() / 2;
		SetHighColor(make_color(0x14, 0x16, 0x1b, 150));
		FillEllipse(BPoint(middle - 10, middle + 26), 18, 14);
		FillRect(BRect(middle + 3, middle - 44, middle + 11, middle + 26));
		FillRect(BRect(middle + 3, middle - 44, middle + 36, middle - 30));

		BString note;
		if (fSearching)
			note = "Looking for the cover...";
		else if (!fOnline)
			note = "No cover in the folder";
		if (note.Length() > 0) {
			SetHighColor(make_color(0xf5, 0xf5, 0xe9, 230));
			DrawString(note, BPoint(middle - StringWidth(note) / 2, bounds.bottom - 12));
		}
		SetDrawingMode(B_OP_COPY);
	}

	virtual void
	MouseDown(BPoint where)
	{
		uint32 buttons = 0;
		Window()->CurrentMessage()->FindInt32("buttons", reinterpret_cast<int32*>(&buttons));
		if ((buttons & B_SECONDARY_MOUSE_BUTTON) == 0)
			return;

		BPopUpMenu* menu = new BPopUpMenu("cover menu", false, false);
		BMenuItem* online = new BMenuItem("Look for covers on the net",
			new BMessage(kMsgCoverOnline));
		online->SetMarked(fOnline);
		menu->AddItem(online);
		menu->AddItem(new BMenuItem("Look for this cover again", new BMessage(kMsgCoverRetry)));
		menu->SetTargetForItems(Window());
		menu->Go(ConvertToScreen(where), true, false, true);
	}

private:
	BBitmap* fBitmap;
	bool fSearching;
	bool fOnline;
};


struct CoverJob {
	BMessenger target;
	BString artist;
	BString album;
	BString title;
	BString folder;
	BString key;
	bool online;
	int32 token;
};


static int32
CoverThread(void* data)
{
	CoverJob* job = static_cast<CoverJob*>(data);
	BString path;
	status_t status = FindCover(job->artist.String(), job->album.String(),
		job->title.String(), job->folder.String(), job->online, path);
	BMessage reply(kMsgCover);
	reply.AddInt32("token", job->token);
	reply.AddString("key", job->key);
	reply.AddBool("online", job->online);
	if (status == B_OK)
		reply.AddString("path", path);
	job->target.SendMessage(&reply);
	delete job;
	return 0;
}


// ------------------------------------------------------------------------------ window

enum ListTab {
	kTabSongs,
	kTabAlbums,
	kTabArtists
};


struct Group {
	BString name;
	BString artist;
	int32 count;
};


class PlayerWindow : public BWindow {
public:
	PlayerWindow()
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
		fNowPlaying->SetHighColor(Mix(text, panel, 40));
		BFont titleFont(be_bold_font);
		titleFont.SetSize(be_bold_font->Size() + 3);
		fTitle = new BStringView("title", "Nothing playing");
		fTitle->SetFont(&titleFont);
		fArtist = new BStringView("artist", "");
		fAlbum = new BStringView("album", "");
		fAlbum->SetHighColor(Mix(text, panel, 40));
		fInfo = new BStringView("info", "");
		fInfo->SetHighColor(Mix(text, panel, 40));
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
	}

	virtual
	~PlayerWindow()
	{
		delete fRunner;
		delete fMeterRunner;
		fEngine.Unload();
	}

	virtual bool
	QuitRequested()
	{
		fSettings.SetInt("volume", static_cast<int32>(fVolumeFraction * 100));
		fSettings.SetBool("covers", fCoversOnline);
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
		_Refresh();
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

	static bool
	_GroupBefore(const Group& first, const Group& second)
	{
		return first.name.ICompare(second.name) < 0;
	}

	void
	_ClearList()
	{
		for (;;) {
			BListItem* item = fSongs->RemoveItem(static_cast<int32>(0));
			if (item == NULL)
				break;
			delete item;
		}
	}

	// The albums or the artists that match the search, with how many songs each holds.
	void
	_BuildGroups(std::vector<Group>& groups, GroupKind kind, const BString& needle)
	{
		for (size_t i = 0; i < fTracks.size(); i++) {
			const Track& track = fTracks[i];
			const BString& name = kind == kGroupAlbum ? track.album : track.artist;
			if (name.Length() == 0)
				continue;
			size_t at = 0;
			while (at < groups.size() && groups[at].name != name)
				at++;
			if (at == groups.size()) {
				Group group;
				group.name = name;
				group.artist = track.artist;
				group.count = 0;
				groups.push_back(group);
			}
			groups[at].count++;
		}
		std::sort(groups.begin(), groups.end(), _GroupBefore);
		for (size_t i = groups.size(); i > 0; i--) {
			const Group& group = groups[i - 1];
			if (needle.Length() > 0 && !Contains(group.name, needle)
				&& !Contains(group.artist, needle))
				groups.erase(groups.begin() + (i - 1));
		}
	}

	// Fills the list for the open tab, the filter and the search box.
	void
	_Refresh()
	{
		_ClearList();
		fTabs->SetCurrent(fTab);

		BString needle(fSearch->Text());
		needle.ToLower();
		fShown.clear();

		if (fTab != kTabSongs) {
			GroupKind kind = fTab == kTabAlbums ? kGroupAlbum : kGroupArtist;
			std::vector<Group> groups;
			_BuildGroups(groups, kind, needle);
			for (size_t i = 0; i < groups.size(); i++) {
				BString detail;
				if (kind == kGroupAlbum && groups[i].artist.Length() > 0)
					detail << groups[i].artist << "  -  ";
				detail << groups[i].count << (groups[i].count == 1 ? " song" : " songs");
				fSongs->AddItem(new GroupItem(kind, groups[i].name, detail));
			}
			_ShowFilter();
			return;
		}

		for (size_t i = 0; i < fTracks.size(); i++) {
			const Track& track = fTracks[i];
			if (fHasFilter && fFilterKind == kGroupAlbum && track.album != fFilterName)
				continue;
			if (fHasFilter && fFilterKind == kGroupArtist && track.artist != fFilterName)
				continue;
			if (needle.Length() > 0 && !Contains(track.title, needle)
				&& !Contains(track.artist, needle) && !Contains(track.album, needle))
				continue;
			fShown.push_back(static_cast<int32>(i));
			fSongs->AddItem(new SongItem(&fTracks[i], static_cast<int32>(i),
				static_cast<int32>(fShown.size()) - 1));
		}
		_ShowFilter();
	}

	// The button that takes the album or artist filter away shows only while there is one.
	void
	_ShowFilter()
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

	// A double click on a song plays it; on an album or an artist it lists its songs.
	void
	_Invoke(int32 row)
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
		_Refresh();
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

	// Asks for the cover of a song on a thread of its own; the answer comes as kMsgCover.
	void
	_RequestCover(const Track& track)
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
	_CoverFound(BMessage* message)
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
	_MoveMeters()
	{
		float left = 0;
		float right = 0;
		if (fEngine.IsLoaded())
			fEngine.Levels(&left, &right);
		fMeterLeft->Follow(left);
		fMeterRight->Follow(right);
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
		if (fCurrent >= 0 && fSongs->IsPlaying() && fTab == kTabSongs)
			fSongs->Invalidate();
	}

	Settings fSettings;
	PlayerEngine fEngine;
	TabStrip* fTabs;
	BButton* fClearFilter;
	BTextControl* fSearch;
	SongListView* fSongs;
	CoverView* fCover;
	BStringView* fNowPlaying;
	BStringView* fTitle;
	BStringView* fArtist;
	BStringView* fAlbum;
	BStringView* fInfo;
	VuMeterView* fMeterLeft;
	VuMeterView* fMeterRight;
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
	std::vector<BString> fMissed;
	ListTab fTab;
	GroupKind fFilterKind;
	BString fFilterName;
	bool fHasFilter;
	int32 fQueuePosition;
	int32 fCurrent;
	int32 fCoverToken;
	BMessageRunner* fRunner;
	BMessageRunner* fMeterRunner;
	bool fScanned;
	bool fCoversOnline;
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
