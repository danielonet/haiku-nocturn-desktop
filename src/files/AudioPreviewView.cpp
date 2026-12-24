/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "AudioPreviewView.h"

#include <algorithm>

#include <LayoutBuilder.h>
#include <Message.h>
#include <Path.h>
#include <SpaceLayoutItem.h>

#include "NocturneDrawing.h"
#include "NocturneFormat.h"
#include "PlayerDefs.h"
#include "PlayerLibrary.h"

using Nocturne::MixColor;


AudioPreviewView::AudioPreviewView()
	:
	BView("sound preview", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSettings("files"),
	fEngine(BMessenger(this)),
	fTickRunner(NULL),
	fMeterRunner(NULL)
{
	fSettings.Load();
	SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));

	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);

	BFont titleFont(be_bold_font);
	titleFont.SetSize(be_bold_font->Size() + 2);
	fTitle = new BStringView("title", "");
	fTitle->SetFont(&titleFont);
	fTitle->SetTruncation(B_TRUNCATE_MIDDLE);
	fInfo = new BStringView("info", "");
	fInfo->SetHighColor(MixColor(text, panel, 40));
	fInfo->SetTruncation(B_TRUNCATE_END);
	BStringView* lines[] = {fTitle, fInfo};
	for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++)
		lines[i]->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));

	fMeterLeft = new VuMeterView("meter left", "L");
	fMeterRight = new VuMeterView("meter right", "R");
	fSeekBar = new SliderView("seek", kMsgSeek, 0);
	fPosition = new BStringView("position", "0:00");
	fRemaining = new BStringView("remaining", "0:00");
	fPlay = new TransportButton(kButtonPlay, kMsgToggle);
	fVolumeBar = new SliderView("volume", kMsgVolume, 80);
	float volume = fSettings.GetInt("previewVolume", 70) / 100.0f;
	fVolumeBar->SetFraction(volume);
	fEngine.SetVolume(volume);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 4)
		.SetInsets(16, 18, 16, 16)
		.Add(fTitle)
		.Add(fInfo)
		.AddStrut(14)
		.AddGroup(B_HORIZONTAL, 8)
			.Add(fMeterLeft)
			.Add(fMeterRight)
		.End()
		.AddStrut(14)
		.AddGroup(B_HORIZONTAL, 8)
			.Add(fPosition)
			.Add(fSeekBar)
			.Add(fRemaining)
		.End()
		.AddStrut(6)
		.AddGroup(B_HORIZONTAL, 8)
			.Add(BSpaceLayoutItem::CreateHorizontalStrut(80))
			.AddGlue()
			.Add(fPlay)
			.AddGlue()
			.Add(fVolumeBar)
		.End()
		.AddGlue()
	.End();
}


AudioPreviewView::~AudioPreviewView()
{
	delete fTickRunner;
	delete fMeterRunner;
	fEngine.Unload();
}


void
AudioPreviewView::Draw(BRect updateRect)
{
	// the children draw themselves; this paints the line along the left side
	SetHighColor(MixColor(ui_color(B_PANEL_BACKGROUND_COLOR), ui_color(B_PANEL_TEXT_COLOR), 18));
	StrokeLine(BPoint(Bounds().left, Bounds().top), BPoint(Bounds().left, Bounds().bottom));
}


void
AudioPreviewView::Clear()
{
	delete fTickRunner;
	fTickRunner = NULL;
	delete fMeterRunner;
	fMeterRunner = NULL;
	fEngine.Unload();
	fPlay->SetPlaying(false);
	fSeekBar->SetFraction(0);
	fMeterLeft->Follow(0);
	fMeterRight->Follow(0);
}


void
AudioPreviewView::SetItem(const FileItem& item)
{
	Clear();
	fTitle->SetText(item.name.String());
	BString size(Nocturne::FormatBytes(static_cast<double>(item.size)));

	BPath path(&item.ref);
	status_t status = path.InitCheck() == B_OK ? fEngine.Load(path.Path()) : B_ERROR;
	if (status != B_OK) {
		fInfo->SetText(status == B_DEVICE_NOT_FOUND ? "No sound output found"
			: "This sound cannot be played");
		fPosition->SetText("0:00");
		fRemaining->SetText("0:00");
		return;
	}
	BString info(fEngine.FormatText());
	info << "  -  " << size;
	fInfo->SetText(info.String());
	fPosition->SetText("0:00");
	BString remaining("-");
	remaining << FormatTime(fEngine.Duration());
	fRemaining->SetText(remaining.String());

	fTickRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgTick), kTickInterval);
	fMeterRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgMeter),
		kMeterInterval);
}


bool
AudioPreviewView::HandleMessage(BMessage* message)
{
	switch (message->what) {
		case kMsgToggle:
			_Toggle();
			return true;
		case kMsgSeek:
		{
			float fraction;
			if (message->FindFloat("fraction", &fraction) == B_OK)
				fEngine.Seek(static_cast<bigtime_t>(fraction * fEngine.Duration()));
			return true;
		}
		case kMsgVolume:
		{
			float fraction;
			if (message->FindFloat("fraction", &fraction) == B_OK) {
				fEngine.SetVolume(fraction);
				fSettings.SetInt("previewVolume", static_cast<int32>(fraction * 100 + 0.5f));
				fSettings.Save();
			}
			return true;
		}
	}
	return false;
}


void
AudioPreviewView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgTick:
			_Tick();
			break;
		case kMsgMeter:
			_MoveMeters();
			break;
		case kMsgTrackEnded:
			_Ended();
			break;
		default:
			BView::MessageReceived(message);
	}
}


void
AudioPreviewView::_Toggle()
{
	if (!fEngine.IsLoaded())
		return;
	if (fEngine.IsPlaying())
		fEngine.Pause();
	else
		fEngine.Play();
	fPlay->SetPlaying(fEngine.IsPlaying());
}


void
AudioPreviewView::_Ended()
{
	// a single sound: back to its start, waiting for the play button
	fEngine.Pause();
	fEngine.Seek(0);
	fPlay->SetPlaying(false);
	fSeekBar->SetFraction(0);
	fPosition->SetText("0:00");
}


void
AudioPreviewView::_MoveMeters()
{
	float left = 0;
	float right = 0;
	if (fEngine.IsLoaded() && fEngine.IsPlaying())
		fEngine.Levels(&left, &right);
	fMeterLeft->Follow(left);
	fMeterRight->Follow(right);
}


void
AudioPreviewView::_Tick()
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
	fRemaining->SetText(remaining.String());
}
