/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PRINTER_POPOVER_H
#define PRINTER_POPOVER_H


#include <vector>

#include <Message.h>
#include <MessageRunner.h>
#include <Point.h>
#include <String.h>
#include <SupportDefs.h>
#include <Window.h>

#include "NocturneLog.h"
#include "PrinterEntry.h"
#include "PrinterJob.h"
#include "PrinterView.h"


// The small panel under the top bar's printer widget: the printers that are set up (a click makes
// one the default) and the printers that were found on the USB and parallel ports and in the
// network (a click sets one up). Haiku's print_server and its drivers do the work.
class PrinterPopover : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "PrinterPopover")
	PrinterPopover(BPoint screenPoint);
	virtual ~PrinterPopover();

	virtual void WindowActivated(bool active);
	virtual void MessageReceived(BMessage* message);

private:
	void _Search();
	void _PortsRead(const BMessage& message);
	void _ChoosePrinter(const BMessage& message);
	void _RemovePrinter(const BMessage& message);
	void _ChooseFound(const BMessage& message);
	void _ChooseDriver(const BMessage& message);
	void _Start(PrinterJobKind kind, const PrinterEntry& printer, const BString& driver);
	void _JobDone(const BMessage& message);
	void _Refresh();
	// Sizes the window to the content and keeps it on the screen.
	void _Fit();

private:
	PrinterView* fView;
	BMessageRunner* fRunner;
	BPoint fAnchor;
	PrinterPanelContent fContent;
	std::vector<PrinterEntry> fPorts;
	std::vector<PrinterEntry> fNetwork;
	PrinterEntry fChosen;
		// the printer that waits for its driver
	bool fWorking;
		// a job other than a search runs
	int32 fTicks;
	int32 fNextSearch;
};


#endif	// PRINTER_POPOVER_H
