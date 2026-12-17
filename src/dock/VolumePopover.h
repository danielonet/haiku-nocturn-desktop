/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VOLUME_POPOVER_H
#define VOLUME_POPOVER_H


// The panel under the top bar's speaker: the master volume with a mute button, the sound
// output to play through, a level for each application that plays sound and the microphone
// level. Haiku's mixer already keeps one gain for each application; this shows them.

#include <string.h>
#include <algorithm>
#include <vector>

#include <Application.h>
#include <MediaAddOn.h>
#include <MediaDefs.h>
#include <MediaRoster.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <ParameterWeb.h>
#include <Roster.h>
#include <Screen.h>
#include <String.h>
#include <View.h>
#include <Window.h>

#include "GlassPanel.h"
#include "NocturneLog.h"


namespace {

const uint32 kVolumeMsgTick = 'vptk';
const uint32 kVolumeMsgSet = 'vpst';
const uint32 kVolumeMsgMute = 'vpmt';
const uint32 kVolumeMsgOutput = 'vpou';
const uint32 kVolumeMsgSettings = 'vpse';

const float kVolumeWidth = 330;
const float kVolumeMasterHeight = 56;
const float kVolumeLabelHeight = 28;
const float kVolumeOutputHeight = 44;
const float kVolumeApplicationHeight = 38;
const float kVolumeMicrophoneHeight = 44;
const float kVolumeMicrophoneLabelHeight = 28;
const float kVolumeLinkHeight = 44;
const int32 kVolumeMaxOutputs = 4;
const int32 kVolumeMaxApplications = 5;

enum {
	kSliderMaster,
	kSliderApplication,
	kSliderMicrophone
};


rgb_color
VolumeBlend(rgb_color from, rgb_color to, float amount)
{
	rgb_color color;
	color.red = static_cast<uint8>(from.red + (to.red - from.red) * amount);
	color.green = static_cast<uint8>(from.green + (to.green - from.green) * amount);
	color.blue = static_cast<uint8>(from.blue + (to.blue - from.blue) * amount);
	color.alpha = 255;
	return color;
}


// A speaker with up to two waves, or a cross when muted.
void
DrawSpeakerGlyph(BView* view, BPoint at, int32 level, bool muted, rgb_color lit, rgb_color dim)
{
	float centerY = at.y + 8;
	view->SetPenSize(1);
	view->SetHighColor(muted ? dim : lit);
	view->FillRect(BRect(at.x + 1, centerY - 2.5f, at.x + 4, centerY + 2.5f));
	view->FillTriangle(BPoint(at.x + 5, centerY - 2.5f), BPoint(at.x + 5, centerY + 2.5f),
		BPoint(at.x + 10, centerY + 6));
	view->FillTriangle(BPoint(at.x + 5, centerY - 2.5f), BPoint(at.x + 10, centerY - 6),
		BPoint(at.x + 10, centerY + 6));
	if (muted) {
		view->SetHighColor(lit);
		view->StrokeLine(BPoint(at.x + 13, centerY - 3), BPoint(at.x + 19, centerY + 3));
		view->StrokeLine(BPoint(at.x + 13, centerY + 3), BPoint(at.x + 19, centerY - 3));
		return;
	}
	view->SetPenSize(1.4);
	view->SetHighColor(level > 0 ? lit : dim);
	view->StrokeArc(BPoint(at.x + 10, centerY), 4, 4, -45, 90);
	view->SetHighColor(level > 50 ? lit : dim);
	view->StrokeArc(BPoint(at.x + 10, centerY), 8, 8, -45, 90);
	view->SetPenSize(1);
}


// A microphone: a capsule on a small stand.
void
DrawMicrophoneGlyph(BView* view, BPoint at, rgb_color lit)
{
	view->SetHighColor(lit);
	view->FillRoundRect(BRect(at.x + 6, at.y + 1, at.x + 12, at.y + 10), 3, 3);
	view->SetPenSize(1.4);
	view->StrokeArc(BPoint(at.x + 9, at.y + 8), 6, 5, 180, 180);
	view->StrokeLine(BPoint(at.x + 9, at.y + 13), BPoint(at.x + 9, at.y + 16));
	view->StrokeLine(BPoint(at.x + 6, at.y + 16), BPoint(at.x + 12, at.y + 16));
	view->SetPenSize(1);
}


// A gain parameter as 0 to 100.
int32
VolumeLevelOf(BContinuousParameter* gain)
{
	float values[8];
	size_t size = sizeof(values);
	bigtime_t when;
	if (gain->GetValue(values, &size, &when) != B_OK || size < sizeof(float))
		return 0;
	float range = gain->MaxValue() - gain->MinValue();
	if (range <= 0)
		return 0;
	return static_cast<int32>((values[0] - gain->MinValue()) * 100 / range + 0.5f);
}


void
VolumeSetLevel(BContinuousParameter* gain, int32 level)
{
	float value = gain->MinValue() + (gain->MaxValue() - gain->MinValue()) * level / 100;
	float values[8];
	int32 channels = std::min<int32>(gain->CountChannels(), 8);
	for (int32 i = 0; i < channels; i++)
		values[i] = value;
	gain->SetValue(values, channels * sizeof(float), system_time());
}


bool
VolumeIsMuted(BDiscreteParameter* mute)
{
	int32 value = 0;
	size_t size = sizeof(value);
	bigtime_t when;
	return mute->GetValue(&value, &size, &when) == B_OK && value != 0;
}


void
VolumeSetMuted(BDiscreteParameter* mute, bool muted)
{
	int32 value = muted ? 1 : 0;
	mute->SetValue(&value, sizeof(value), system_time());
}


// One line of the panel: a name, a level and, for applications, a mute state.
struct VolumeItem {
	BString name;
	BString detail;
	int32 level;
	bool muted;
	bool canMute;
	bool current;
};


// The drawing: all of it is done here, so the panel looks like the network panel.
class VolumeView : public BView {
public:
	VolumeView(BRect frame)
		:
		BView(frame, "volume", B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS),
		fHasMicrophone(false),
		fDragKind(-1),
		fDragIndex(0),
		fHover(-1),
		fBackdrop(NULL)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fMaster.level = 0;
		fMaster.muted = false;
		fMaster.canMute = true;
		fMaster.current = false;
		fMicrophone = fMaster;
	}

	virtual ~VolumeView()
	{
		delete fBackdrop;
	}

	// the copy of the desktop behind the panel, see GlassPanel.h; the view owns it
	void
	SetBackdrop(BBitmap* backdrop)
	{
		delete fBackdrop;
		fBackdrop = backdrop;
		Invalidate();
	}

	void
	SetContent(const VolumeItem& master, const std::vector<VolumeItem>& outputs,
		const std::vector<VolumeItem>& applications, bool hasMicrophone,
		const VolumeItem& microphone)
	{
		// a slider that is being dragged keeps the value under the pointer
		VolumeItem keepMaster = master;
		if (fDragKind == kSliderMaster)
			keepMaster.level = fMaster.level;
		fMaster = keepMaster;
		fOutputs = outputs;
		fApplications = applications;
		fHasMicrophone = hasMicrophone;
		fMicrophone = microphone;
		Invalidate();
	}

	float
	PreferredHeight() const
	{
		Layout layout;
		_Layout(layout);
		return layout.height;
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		rgb_color raised = VolumeBlend(panel, text, 0.08f);
		rgb_color line = VolumeBlend(panel, text, 0.16f);
		if (fBackdrop != NULL) {
			// over the glass the boxes and lines are the text color, faint
			raised = text;
			raised.alpha = 30;
			line = text;
			line.alpha = 44;
		}
		rgb_color quiet = VolumeBlend(text, panel, 0.45f);
		rgb_color faint = VolumeBlend(text, panel, 0.8f);
		BRect bounds = Bounds();

		if (fBackdrop != NULL)
			DrawGlassPanel(this, fBackdrop, panel);
		else {
			SetDrawingMode(B_OP_COPY);
			SetHighColor(panel);
			FillRect(bounds);
			SetHighColor(line);
			StrokeRect(bounds);
		}

		Layout layout;
		_Layout(layout);

		// the master volume
		DrawSpeakerGlyph(this, BPoint(layout.master.left + 2, layout.master.top + 18),
			fMaster.level, fMaster.muted, text, faint);
		_DrawSlider(layout.masterTrack, fMaster.level, fMaster.muted ? faint : accent, faint, text);
		_DrawPercent(layout.master, fMaster.level, quiet);

		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.85f);

		if (!fOutputs.empty()) {
			_DrawSeparator(layout.outputLabel.top, line, bounds);
			SetHighColor(quiet);
			SetFont(&small);
			DrawString("OUTPUT", BPoint(18, layout.outputLabel.top + 19));
			SetFont(be_plain_font);
			for (size_t i = 0; i < fOutputs.size(); i++) {
				BRect row = layout.outputs[i];
				if (static_cast<int32>(i) == fHover) {
					SetHighColor(raised);
					FillRoundRect(row.InsetByCopy(6, 2), 8, 8);
				}
				if (fOutputs[i].current) {
					SetHighColor(accent);
					SetPenSize(2);
					StrokeLine(BPoint(row.left + 16, row.top + 22),
						BPoint(row.left + 20, row.top + 26));
					StrokeLine(BPoint(row.left + 20, row.top + 26),
						BPoint(row.left + 27, row.top + 16));
					SetPenSize(1);
				}
				BFont bold(be_bold_font);
				SetFont(&bold);
				SetHighColor(text);
				DrawString(fOutputs[i].name.String(), BPoint(row.left + 36, row.top + 19));
				SetFont(be_plain_font);
				SetHighColor(quiet);
				DrawString(fOutputs[i].detail.String(), BPoint(row.left + 36, row.top + 35));
			}
		}

		if (!fApplications.empty()) {
			_DrawSeparator(layout.applicationLabel.top, line, bounds);
			SetHighColor(quiet);
			SetFont(&small);
			DrawString("APPLICATIONS", BPoint(18, layout.applicationLabel.top + 19));
			SetFont(be_plain_font);
			for (size_t i = 0; i < fApplications.size(); i++) {
				const VolumeItem& item = fApplications[i];
				BRect row = layout.applications[i];
				SetHighColor(item.muted ? faint : text);
				BString name(item.name);
				TruncateString(&name, B_TRUNCATE_END, 92);
				DrawString(name.String(), BPoint(row.left + 18, row.top + 24));
				_DrawSlider(layout.applicationTracks[i], item.level,
					item.muted ? faint : accent, faint, text);
				_DrawPercent(row, item.level, quiet);
			}
		}

		if (fHasMicrophone) {
			_DrawSeparator(layout.microphoneLabel.top, line, bounds);
			SetHighColor(quiet);
			SetFont(&small);
			DrawString("MICROPHONE", BPoint(18, layout.microphoneLabel.top + 19));
			SetFont(be_plain_font);
			DrawMicrophoneGlyph(this, BPoint(layout.microphone.left + 4, layout.microphone.top + 12),
				text);
			_DrawSlider(layout.microphoneTrack, fMicrophone.level, accent, faint, text);
			_DrawPercent(layout.microphone, fMicrophone.level, quiet);
		}

		_DrawSeparator(layout.link.top, line, bounds);
		SetHighColor(accent);
		DrawString("Sound settings" B_UTF8_ELLIPSIS, BPoint(18, layout.link.top + 27));
	}

	virtual void
	MouseDown(BPoint where)
	{
		Layout layout;
		_Layout(layout);

		if (layout.masterTrack.InsetByCopy(-8, -12).Contains(where)) {
			_StartDrag(kSliderMaster, 0, layout.masterTrack, where);
			return;
		}
		if (BRect(layout.master.left, layout.master.top, layout.masterTrack.left - 8,
				layout.master.bottom).Contains(where)) {
			BMessage message(kVolumeMsgMute);
			message.AddInt32("kind", kSliderMaster);
			Window()->PostMessage(&message);
			return;
		}
		for (size_t i = 0; i < fApplications.size(); i++) {
			if (layout.applicationTracks[i].InsetByCopy(-8, -12).Contains(where)) {
				_StartDrag(kSliderApplication, i, layout.applicationTracks[i], where);
				return;
			}
			BRect label(layout.applications[i].left, layout.applications[i].top,
				layout.applicationTracks[i].left - 8, layout.applications[i].bottom);
			if (fApplications[i].canMute && label.Contains(where)) {
				BMessage message(kVolumeMsgMute);
				message.AddInt32("kind", kSliderApplication);
				message.AddInt32("index", i);
				Window()->PostMessage(&message);
				return;
			}
		}
		if (fHasMicrophone && layout.microphoneTrack.InsetByCopy(-8, -12).Contains(where)) {
			_StartDrag(kSliderMicrophone, 0, layout.microphoneTrack, where);
			return;
		}
		for (size_t i = 0; i < fOutputs.size(); i++) {
			if (layout.outputs[i].Contains(where)) {
				BMessage message(kVolumeMsgOutput);
				message.AddInt32("index", i);
				Window()->PostMessage(&message);
				return;
			}
		}
		if (layout.link.Contains(where))
			Window()->PostMessage(kVolumeMsgSettings);
	}

	virtual void
	MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
	{
		if (fDragKind >= 0) {
			_Drag(where);
			return;
		}
		Layout layout;
		_Layout(layout);
		int32 hover = -1;
		for (size_t i = 0; i < fOutputs.size(); i++) {
			if (layout.outputs[i].Contains(where))
				hover = static_cast<int32>(i);
		}
		if (transit == B_EXITED_VIEW)
			hover = -1;
		if (hover != fHover) {
			fHover = hover;
			Invalidate();
		}
	}

	virtual void
	MouseUp(BPoint where)
	{
		fDragKind = -1;
	}

private:
	struct Layout {
		BRect master;
		BRect masterTrack;
		BRect outputLabel;
		BRect outputs[kVolumeMaxOutputs];
		BRect applicationLabel;
		BRect applications[kVolumeMaxApplications];
		BRect applicationTracks[kVolumeMaxApplications];
		BRect microphoneLabel;
		BRect microphone;
		BRect microphoneTrack;
		BRect link;
		float height;
	};

	void
	_Layout(Layout& layout) const
	{
		float width = kVolumeWidth;
		float top = 0;
		layout.master = BRect(14, top, width - 14, top + kVolumeMasterHeight - 1);
		layout.masterTrack = BRect(52, top + 28, width - 62, top + 31);
		top += kVolumeMasterHeight;

		if (!fOutputs.empty()) {
			layout.outputLabel = BRect(0, top, width, top + kVolumeLabelHeight - 1);
			top += kVolumeLabelHeight;
			for (size_t i = 0; i < fOutputs.size() && i < kVolumeMaxOutputs; i++) {
				layout.outputs[i] = BRect(0, top, width, top + kVolumeOutputHeight - 1);
				top += kVolumeOutputHeight;
			}
		}
		if (!fApplications.empty()) {
			layout.applicationLabel = BRect(0, top, width, top + kVolumeLabelHeight - 1);
			top += kVolumeLabelHeight;
			for (size_t i = 0; i < fApplications.size() && i < kVolumeMaxApplications; i++) {
				layout.applications[i] = BRect(0, top, width, top + kVolumeApplicationHeight - 1);
				layout.applicationTracks[i]
					= BRect(114, top + 18, width - 62, top + 21);
				top += kVolumeApplicationHeight;
			}
		}
		if (fHasMicrophone) {
			layout.microphoneLabel = BRect(0, top, width, top + kVolumeMicrophoneLabelHeight - 1);
			top += kVolumeMicrophoneLabelHeight;
			layout.microphone = BRect(14, top, width - 14, top + kVolumeMicrophoneHeight - 1);
			layout.microphoneTrack = BRect(52, top + 20, width - 62, top + 23);
			top += kVolumeMicrophoneHeight;
		}
		layout.link = BRect(0, top, width, top + kVolumeLinkHeight - 1);
		layout.height = top + kVolumeLinkHeight;
	}

	void
	_DrawSeparator(float top, rgb_color line, BRect bounds)
	{
		SetHighColor(line);
		StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
	}

	void
	_DrawSlider(BRect track, int32 level, rgb_color fill, rgb_color rest, rgb_color knob)
	{
		SetHighColor(rest);
		FillRoundRect(track, 3, 3);
		float x = track.left + track.Width() * level / 100;
		if (level > 0) {
			SetHighColor(fill);
			FillRoundRect(BRect(track.left, track.top, x, track.bottom), 3, 3);
		}
		float middle = (track.top + track.bottom) / 2;
		SetHighColor(knob);
		FillEllipse(BPoint(x, middle), 8, 8);
	}

	void
	_DrawPercent(BRect row, int32 level, rgb_color color)
	{
		BString percent;
		percent << level << "%";
		SetHighColor(color);
		SetFont(be_plain_font);
		DrawString(percent.String(),
			BPoint(row.right - StringWidth(percent.String()),
				(row.top + row.bottom) / 2 + 5));
	}

	void
	_StartDrag(int32 kind, int32 index, BRect track, BPoint where)
	{
		fDragKind = kind;
		fDragIndex = index;
		fDragTrack = track;
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
		_Drag(where);
	}

	void
	_Drag(BPoint where)
	{
		int32 level = static_cast<int32>(
			(where.x - fDragTrack.left) * 100 / fDragTrack.Width() + 0.5f);
		level = std::max<int32>(0, std::min<int32>(100, level));
		if (fDragKind == kSliderMaster)
			fMaster.level = level;
		else if (fDragKind == kSliderApplication && fDragIndex < fApplications.size())
			fApplications[fDragIndex].level = level;
		else if (fDragKind == kSliderMicrophone)
			fMicrophone.level = level;
		Invalidate();
		BMessage message(kVolumeMsgSet);
		message.AddInt32("kind", fDragKind);
		message.AddInt32("index", fDragIndex);
		message.AddInt32("level", level);
		Window()->PostMessage(&message);
	}

	VolumeItem fMaster;
	std::vector<VolumeItem> fOutputs;
	std::vector<VolumeItem> fApplications;
	bool fHasMicrophone;
	VolumeItem fMicrophone;
	int32 fDragKind;
	size_t fDragIndex;
	BRect fDragTrack;
	int32 fHover;
	BBitmap* fBackdrop;
};


class VolumePopover : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "VolumePopover")
	VolumePopover(BPoint screenPoint)
		:
		BWindow(BRect(screenPoint.x, screenPoint.y, screenPoint.x + kVolumeWidth,
				screenPoint.y + 200),
			"Volume", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS, B_ALL_WORKSPACES),
		fRunner(NULL),
		fAnchor(screenPoint),
		fMixerWeb(NULL),
		fInputWeb(NULL),
		fMasterGain(NULL),
		fMasterMute(NULL),
		fMicrophoneGain(NULL)
	{
		fView = new VolumeView(Bounds());
		AddChild(fView);
		_Connect();
		_Refresh();
		// the panel is not shown yet, so the screen behind it can be copied now
		fView->SetBackdrop(CaptureGlassBackdrop(Frame(), kVolumeWidth));
		fRunner = new BMessageRunner(BMessenger(this), new BMessage(kVolumeMsgTick), 1000000);
	}

	~VolumePopover()
	{
		delete fRunner;
		delete fMixerWeb;
		delete fInputWeb;
	}

	virtual void
	WindowActivated(bool active)
	{
		if (!active)
			PostMessage(B_QUIT_REQUESTED);
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kVolumeMsgTick:
				_Refresh();
				break;
			case kVolumeMsgSet:
				_SetLevel(message);
				break;
			case kVolumeMsgMute:
				_ToggleMute(message);
				break;
			case kVolumeMsgOutput:
			{
				int32 index;
				if (message->FindInt32("index", &index) == B_OK)
					_ChooseOutput(index);
				break;
			}
			case kVolumeMsgSettings:
				be_roster->Launch("application/x-vnd.Haiku-Media");
				PostMessage(B_QUIT_REQUESTED);
				break;
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	struct Application {
		BString name;
		BContinuousParameter* gain;
		BDiscreteParameter* mute;
	};

	// The mixer's web holds, under "Gain controls", one group for the master output (a gain of
	// kind B_MASTER_GAIN and its mute, there only while the mixer is connected to a sound
	// output) and one group for each application that plays sound. The groups have no name:
	// an application's name is the label of a B_WEB_BUFFER_INPUT parameter in its group.
	// The web is read again each time the panel opens.
	void
	_Connect()
	{
		BMediaRoster* roster = BMediaRoster::Roster();
		if (roster == NULL)
			return;

		media_node mixer;
		if (roster->GetAudioMixer(&mixer) == B_OK
			&& roster->GetParameterWebFor(mixer, &fMixerWeb) == B_OK) {
			for (int32 i = 0; i < fMixerWeb->CountParameters(); i++) {
				BParameter* parameter = fMixerWeb->ParameterAt(i);
				if (parameter->Type() == BParameter::B_CONTINUOUS_PARAMETER
					&& strcmp(parameter->Kind(), B_MASTER_GAIN) == 0)
					fMasterGain = static_cast<BContinuousParameter*>(parameter);
			}
			// the mute that sits with the master gain, not the first one in the web
			BParameterGroup* masterGroup = fMasterGain != NULL ? fMasterGain->Group() : NULL;
			for (int32 i = 0; masterGroup != NULL && i < masterGroup->CountParameters(); i++) {
				BParameter* parameter = masterGroup->ParameterAt(i);
				if (parameter->Type() == BParameter::B_DISCRETE_PARAMETER
					&& strcmp(parameter->Kind(), B_MUTE) == 0)
					fMasterMute = static_cast<BDiscreteParameter*>(parameter);
			}
			for (int32 i = 0; i < fMixerWeb->CountGroups(); i++)
				_FindApplications(fMixerWeb->GroupAt(i));
		}

		media_node input;
		if (roster->GetAudioInput(&input) == B_OK
			&& roster->GetParameterWebFor(input, &fInputWeb) == B_OK) {
			for (int32 i = 0; i < fInputWeb->CountParameters() && fMicrophoneGain == NULL;
					i++) {
				BParameter* parameter = fInputWeb->ParameterAt(i);
				if (parameter->Type() != BParameter::B_CONTINUOUS_PARAMETER)
					continue;
				const char* kind = parameter->Kind();
				if (strcmp(kind, B_MASTER_GAIN) == 0 || strcmp(kind, B_GAIN) == 0
					|| strcmp(kind, B_LEVEL) == 0)
					fMicrophoneGain = static_cast<BContinuousParameter*>(parameter);
			}
		}
	}

	// A group with a B_WEB_BUFFER_INPUT label and a B_GAIN of its own is an application. The
	// channel mapping groups have gains too, but no such label.
	void
	_FindApplications(BParameterGroup* group)
	{
		for (int32 i = 0; i < group->CountGroups(); i++)
			_FindApplications(group->GroupAt(i));

		Application application;
		application.gain = NULL;
		application.mute = NULL;
		for (int32 i = 0; i < group->CountParameters(); i++) {
			BParameter* parameter = group->ParameterAt(i);
			const char* kind = parameter->Kind();
			if (parameter->Type() == BParameter::B_NULL_PARAMETER
				&& strcmp(kind, B_WEB_BUFFER_INPUT) == 0 && application.name.Length() == 0)
				application.name = parameter->Name();
			else if (parameter->Type() == BParameter::B_CONTINUOUS_PARAMETER
				&& application.gain == NULL && strcmp(kind, B_GAIN) == 0)
				application.gain = static_cast<BContinuousParameter*>(parameter);
			else if (parameter->Type() == BParameter::B_DISCRETE_PARAMETER
				&& application.mute == NULL && strcmp(kind, B_MUTE) == 0)
				application.mute = static_cast<BDiscreteParameter*>(parameter);
		}
		if (application.gain != NULL && application.name.Length() > 0)
			fApplications.push_back(application);
	}

	void
	_Refresh()
	{
		VolumeItem master;
		master.level = fMasterGain != NULL ? VolumeLevelOf(fMasterGain) : 0;
		master.muted = fMasterMute != NULL && VolumeIsMuted(fMasterMute);
		master.canMute = fMasterMute != NULL;
		master.current = false;

		std::vector<VolumeItem> applications;
		for (size_t i = 0; i < fApplications.size() && i < kVolumeMaxApplications; i++) {
			VolumeItem item;
			item.name = fApplications[i].name;
			item.level = VolumeLevelOf(fApplications[i].gain);
			item.muted = fApplications[i].mute != NULL && VolumeIsMuted(fApplications[i].mute);
			item.canMute = fApplications[i].mute != NULL;
			item.current = false;
			applications.push_back(item);
		}

		VolumeItem microphone;
		microphone.level = fMicrophoneGain != NULL ? VolumeLevelOf(fMicrophoneGain) : 0;
		microphone.muted = false;
		microphone.canMute = false;
		microphone.current = false;

		std::vector<VolumeItem> outputs;
		_ListOutputs(outputs);

		fView->SetContent(master, outputs, applications, fMicrophoneGain != NULL, microphone);
		_Fit();
	}

	// The sound outputs the media kit knows, the one in use marked.
	void
	_ListOutputs(std::vector<VolumeItem>& outputs)
	{
		BMediaRoster* roster = BMediaRoster::Roster();
		if (roster == NULL)
			return;
		fOutputInfos.clear();

		media_format format;
		format.type = B_MEDIA_RAW_AUDIO;
		format.u.raw_audio = media_raw_audio_format::wildcard;
		dormant_node_info infos[kVolumeMaxOutputs];
		int32 count = kVolumeMaxOutputs;
		if (roster->GetDormantNodes(infos, &count, &format, NULL, NULL,
				B_BUFFER_CONSUMER | B_PHYSICAL_OUTPUT) != B_OK)
			return;

		dormant_node_info current;
		bool hasCurrent = false;
		media_node node;
		if (roster->GetAudioOutput(&node) == B_OK)
			hasCurrent = roster->GetDormantNodeFor(node, &current) == B_OK;

		for (int32 i = 0; i < count; i++) {
			VolumeItem item;
			item.name = infos[i].name;
			item.detail = "Sound output";
			item.level = 0;
			item.muted = false;
			item.canMute = false;
			item.current = hasCurrent && infos[i].addon == current.addon
				&& infos[i].flavor_id == current.flavor_id;
			outputs.push_back(item);
			fOutputInfos.push_back(infos[i]);
		}
	}

	void
	_ChooseOutput(int32 index)
	{
		BMediaRoster* roster = BMediaRoster::Roster();
		if (roster == NULL || index < 0 || static_cast<size_t>(index) >= fOutputInfos.size())
			return;
		roster->SetAudioOutput(fOutputInfos[index]);
		_Refresh();
	}

	void
	_SetLevel(BMessage* message)
	{
		int32 kind;
		int32 index;
		int32 level;
		if (message->FindInt32("kind", &kind) != B_OK
			|| message->FindInt32("index", &index) != B_OK
			|| message->FindInt32("level", &level) != B_OK)
			return;
		if (kind == kSliderMaster && fMasterGain != NULL)
			VolumeSetLevel(fMasterGain, level);
		else if (kind == kSliderApplication && index >= 0
			&& static_cast<size_t>(index) < fApplications.size())
			VolumeSetLevel(fApplications[index].gain, level);
		else if (kind == kSliderMicrophone && fMicrophoneGain != NULL)
			VolumeSetLevel(fMicrophoneGain, level);
	}

	void
	_ToggleMute(BMessage* message)
	{
		int32 kind;
		if (message->FindInt32("kind", &kind) != B_OK)
			return;
		BDiscreteParameter* mute = NULL;
		if (kind == kSliderMaster)
			mute = fMasterMute;
		else {
			int32 index;
			if (message->FindInt32("index", &index) == B_OK && index >= 0
				&& static_cast<size_t>(index) < fApplications.size())
				mute = fApplications[index].mute;
		}
		if (mute != NULL)
			VolumeSetMuted(mute, !VolumeIsMuted(mute));
		_Refresh();
	}

	// Sizes the window to the content and keeps it on the screen.
	void
	_Fit()
	{
		BRect screen = BScreen(this).Frame();
		float x = std::min(fAnchor.x, screen.right - kVolumeWidth - 8);
		MoveTo(std::max(x, screen.left + 8), fAnchor.y);
		ResizeTo(kVolumeWidth, fView->PreferredHeight());
	}

	BMessageRunner* fRunner;
	VolumeView* fView;
	BPoint fAnchor;
	BParameterWeb* fMixerWeb;
	BParameterWeb* fInputWeb;
	BContinuousParameter* fMasterGain;
	BDiscreteParameter* fMasterMute;
	BContinuousParameter* fMicrophoneGain;
	std::vector<Application> fApplications;
	std::vector<dormant_node_info> fOutputInfos;
};


}	// namespace


#endif	// VOLUME_POPOVER_H
