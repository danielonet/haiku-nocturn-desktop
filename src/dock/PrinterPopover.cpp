/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PrinterPopover.h"

#include <algorithm>

#include <Messenger.h>
#include <Screen.h>

#include "GlassPanel.h"
#include "PrinterServer.h"
#include "TopBarGlyphs.h"


static const uint32 kPrinterMsgTick = 'prTk';
static const float kPanelWidth = 330;
static const bigtime_t kTickInterval = 250000;
static const int32 kRefreshTicks = 6;
static const int32 kSearchTicks = 40;
	// the next search starts ten seconds after the last has ended
static const char* const kNoServer = "Haiku's print server does not answer";


// The printer of a click, or NULL when the list has changed since it was drawn.
static const PrinterEntry*
ClickedPrinter(const BMessage& message, const std::vector<PrinterEntry>& printers)
{
	int32 index = message.GetInt32("index", -1);
	if (index < 0 || index >= static_cast<int32>(printers.size())
		|| printers[index].name != message.GetString("name", ""))
		return NULL;
	return &printers[index];
}


PrinterPopover::PrinterPopover(BPoint screenPoint)
	:
	BWindow(BRect(screenPoint.x, screenPoint.y, screenPoint.x + kPanelWidth, screenPoint.y + 200),
		"Printers", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS, B_ALL_WORKSPACES),
	fView(NULL),
	fRunner(NULL),
	fAnchor(screenPoint),
	fWorking(false),
	fTicks(0),
	fNextSearch(0)
{
	fView = new PrinterView(Bounds());
	AddChild(fView);
	_Search();
	_Refresh();
	// the panel is not shown yet, so the screen behind it can be copied now
	fView->SetBackdrop(CaptureGlassBackdrop(Frame(), kPanelWidth));
	fRunner = new BMessageRunner(BMessenger(this), new BMessage(kPrinterMsgTick), kTickInterval);
}


PrinterPopover::~PrinterPopover()
{
	delete fRunner;
}


void
PrinterPopover::WindowActivated(bool active)
{
	// the window of a driver takes the focus while a printer is being set up
	if (!active && fContent.mode != kPrinterPanelBusy)
		PostMessage(B_QUIT_REQUESTED);
}


void
PrinterPopover::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kPrinterMsgTick:
			fView->Spin();
			fTicks++;
			if (fTicks % kRefreshTicks == 0)
				_Refresh();
			if (!fContent.searching && fContent.mode == kPrinterPanelList
				&& fTicks >= fNextSearch)
				_Search();
			break;

		case kPrinterMsgPorts:
			_PortsRead(*message);
			break;

		case kPrinterMsgNetwork:
			UnpackPrinters(*message, fNetwork);
			fContent.searching = false;
			fNextSearch = fTicks + kSearchTicks;
			_Refresh();
			break;

		case kPrinterMsgChoose:
			_ChoosePrinter(*message);
			break;

		case kPrinterMsgRemove:
			_RemovePrinter(*message);
			break;

		case kPrinterMsgFound:
			_ChooseFound(*message);
			break;

		case kPrinterMsgDriver:
			_ChooseDriver(*message);
			break;

		case kPrinterMsgBack:
			// work that has begun goes on without the panel
			if (fContent.mode == kPrinterPanelBusy) {
				PostMessage(B_QUIT_REQUESTED);
				break;
			}
			fContent.mode = kPrinterPanelList;
			_Refresh();
			break;

		case kPrinterMsgJobDone:
			_JobDone(*message);
			break;

		case kPrinterMsgSettings:
			OpenPreferences("Printers");
			PostMessage(B_QUIT_REQUESTED);
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
PrinterPopover::_Search()
{
	PrinterJob job;
	job.kind = kPrinterSearch;
	job.target = BMessenger(this);
	fContent.searching = StartPrinterJob(job) == B_OK;
	fNextSearch = fTicks + kSearchTicks;
}


void
PrinterPopover::_PortsRead(const BMessage& message)
{
	// The message has no default printer when the print_server did not answer. While it sets up a
	// printer that is no failure: it waits for the person then.
	BString name;
	if (message.FindString("default", &name) != B_OK) {
		if (fWorking)
			return;
		fContent.status = kNoServer;
	} else {
		fContent.defaultName = name;
		if (fContent.status == kNoServer)
			fContent.status = "";
	}
	UnpackPrinters(message, fPorts);
	_Refresh();
}


void
PrinterPopover::_ChoosePrinter(const BMessage& message)
{
	const PrinterEntry* printer = ClickedPrinter(message, fContent.printers);
	if (printer != NULL && printer->name != fContent.defaultName)
		_Start(kPrinterSetDefault, *printer, "");
}


void
PrinterPopover::_RemovePrinter(const BMessage& message)
{
	const PrinterEntry* printer = ClickedPrinter(message, fContent.printers);
	if (printer != NULL)
		_Start(kPrinterRemove, *printer, "");
}


void
PrinterPopover::_ChooseFound(const BMessage& message)
{
	const PrinterEntry* printer = ClickedPrinter(message, fContent.found);
	if (printer == NULL || fWorking || fContent.mode != kPrinterPanelList)
		return;
	fChosen = *printer;
	fContent.status = "";
	ListPrinterDrivers(fContent.drivers);
	BString driver = PrinterDriverFor(fChosen.formats, fContent.drivers);
	if (driver.Length() > 0) {
		_Start(kPrinterAdd, fChosen, driver);
		return;
	}
	fContent.mode = kPrinterPanelDrivers;
	fContent.subject = fChosen.name;
	_Refresh();
}


void
PrinterPopover::_ChooseDriver(const BMessage& message)
{
	int32 index = message.GetInt32("index", -1);
	if (fContent.mode != kPrinterPanelDrivers || index < 0
		|| index >= static_cast<int32>(fContent.drivers.size()))
		return;
	_Start(kPrinterAdd, fChosen, fContent.drivers[index]);
}


void
PrinterPopover::_Start(PrinterJobKind kind, const PrinterEntry& printer, const BString& driver)
{
	if (fWorking)
		return;
	PrinterJob job;
	job.kind = kind;
	job.printer = printer;
	job.driver = driver;
	job.target = BMessenger(this);
	fContent.subject = printer.name;
	fContent.status = "";
	fWorking = StartPrinterJob(job) == B_OK;
	if (!fWorking)
		fContent.status = "Could not start";
	else if (kind == kPrinterAdd) {
		// the other jobs take no time worth a card
		fContent.mode = kPrinterPanelBusy;
	}
	_Refresh();
}


void
PrinterPopover::_JobDone(const BMessage& message)
{
	int32 kind = message.GetInt32("job", kPrinterAdd);
	BString name = message.GetString("name", "");
	fWorking = false;
	fContent.mode = kPrinterPanelList;
	fContent.status = "";
	if (message.GetInt32("status", B_ERROR) != B_OK) {
		switch (kind) {
			case kPrinterAdd:
				fContent.status << "Could not set up " << name;
				break;
			case kPrinterSetDefault:
				fContent.status << "Could not switch to " << name;
				break;
			case kPrinterRemove:
				// the usual reason: the server keeps a printer that has documents
				fContent.status << "Could not remove " << name;
				for (size_t i = 0; i < fContent.printers.size(); i++) {
					if (fContent.printers[i].name == name
						&& fContent.printers[i].waiting + fContent.printers[i].failed > 0)
						fContent.status = "It still has documents, see Printer settings";
				}
				break;
		}
	} else if (kind == kPrinterAdd || kind == kPrinterSetDefault)
		fContent.defaultName = name;
	else if (kind == kPrinterRemove && name == fContent.defaultName)
		fContent.defaultName = "";

	_Refresh();
	// the search also reads which printer is the default now
	if (!fContent.searching)
		_Search();
	if (!IsActive())
		Activate();
}


void
PrinterPopover::_Refresh()
{
	ReadPrinters(fContent.printers);
	fContent.found.clear();
	for (size_t i = 0; i < fPorts.size() + fNetwork.size(); i++) {
		const PrinterEntry& printer
			= i < fPorts.size() ? fPorts[i] : fNetwork[i - fPorts.size()];
		if (!PrinterIsSetUp(printer, fContent.printers))
			fContent.found.push_back(printer);
	}
	fView->SetContent(fContent);
	_Fit();
}


void
PrinterPopover::_Fit()
{
	BRect screen = BScreen(this).Frame();
	float left = std::min(fAnchor.x, screen.right - kPanelWidth - 8);
	MoveTo(std::max(left, screen.left + 8), fAnchor.y);
	ResizeTo(kPanelWidth, fView->PreferredHeight());
}
