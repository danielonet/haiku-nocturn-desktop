/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PRINTER_VIEW_H
#define PRINTER_VIEW_H


#include <vector>

#include <Bitmap.h>
#include <Font.h>
#include <GraphicsDefs.h>
#include <Message.h>
#include <Rect.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>

#include "PrinterEntry.h"


// Messages to the window. The ones for a row have its "index" and its "name", so that a list that
// has changed since it was drawn does not act on another printer.
static const uint32 kPrinterMsgChoose = 'prCh';
static const uint32 kPrinterMsgRemove = 'prRm';
static const uint32 kPrinterMsgFound = 'prFd';
static const uint32 kPrinterMsgDriver = 'prDr';
static const uint32 kPrinterMsgBack = 'prBk';
static const uint32 kPrinterMsgSettings = 'prSt';


enum PrinterPanelMode {
	kPrinterPanelList,
		// the printers that are set up and those that were found
	kPrinterPanelDrivers,
		// the drivers to choose from for a printer that was found
	kPrinterPanelBusy
		// a printer is being added, chosen or removed
};


// Everything the panel shows.
struct PrinterPanelContent {
	PrinterPanelContent()
		:
		mode(kPrinterPanelList),
		searching(false)
	{
	}

	PrinterPanelMode mode;
	BString defaultName;
	std::vector<PrinterEntry> printers;
	std::vector<PrinterEntry> found;
	bool searching;
	std::vector<BString> drivers;
	BString subject;
		// the name of the printer the drivers or the work are for
	BString status;
};


// The drawing of the Printers panel. It looks and works like the Bluetooth panel: a header, the
// printers that are set up, the printers that were found, and the settings link. Lists that are
// longer than their part of the panel scroll with the wheel.
class PrinterView : public BView {
public:
	PrinterView(BRect frame);
	virtual ~PrinterView();

	// the copy of the desktop behind the panel, see GlassPanel.h; the view owns it
	void SetBackdrop(BBitmap* backdrop);
	void SetContent(const PrinterPanelContent& content);
	void Spin();
	float PreferredHeight() const;

	virtual void Draw(BRect updateRect);
	virtual void MessageReceived(BMessage* message);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage);
	virtual void MouseDown(BPoint where);

private:
	// A place that can be clicked, as it was drawn last.
	struct Target {
		BRect frame;
		uint32 what;
		int32 index;
		BString name;
	};

	struct Colors {
		rgb_color panel;
		rgb_color text;
		rgb_color accent;
		rgb_color raised;
		rgb_color line;
		rgb_color quiet;
		rgb_color faint;
	};

	// A list that shows a part of its rows.
	struct List {
		int32 first;
		BRect frame;
	};

	void _DrawHeader(const Colors& colors);
	float _DrawTitle(const char* title, size_t count, int32 shown, const List& list, bool spinning,
		float top, const Colors& colors);
	float _DrawEmpty(const char* text, float top, const Colors& colors);
	void _DrawRow(const BRect& row, const PrinterEntry& printer, const BString& state,
		bool isDefault, bool hover, bool canRemove, const Colors& colors);
	float _DrawPrinters(float top, const Colors& colors);
	float _DrawFound(float top, const Colors& colors);
	float _DrawDrivers(float top, const Colors& colors);
	float _DrawBusy(float top, const Colors& colors);
	void _DrawButton(const BRect& frame, const char* label, const Colors& colors);
	void _DrawSpinner(BPoint center, const Colors& colors);
	void _DrawText(const BString& text, BPoint where, float right);
	void _AddTarget(const BRect& frame, uint32 what, int32 index, const BString& name);
	bool _IsHovered(uint32 what, int32 index) const;
	const Target* _TargetAt(BPoint where) const;
	static int32 _Shown(size_t count, int32 most);
	static void _Limit(List& list, size_t count, int32 most);

private:
	PrinterPanelContent fContent;
	std::vector<Target> fTargets;
	List fPrinterList;
	List fFoundList;
	List fDriverList;
	uint32 fHoverWhat;
	int32 fHoverIndex;
	int32 fSpin;
	BBitmap* fBackdrop;
};


#endif	// PRINTER_VIEW_H
