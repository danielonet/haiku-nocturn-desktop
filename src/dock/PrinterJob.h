/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PRINTER_JOB_H
#define PRINTER_JOB_H


#include <vector>

#include <Message.h>
#include <Messenger.h>
#include <String.h>
#include <SupportDefs.h>

#include "PrinterEntry.h"


// Messages to the target of a job. The first two come from a search: the default printer (the
// field "default", missing when the print_server does not answer) with the printers on the ports
// at once, then, as the end of the search, the printers of the network. The last is the end of
// any other job, with "job", "status" and "name".
static const uint32 kPrinterMsgPorts = 'prPt';
static const uint32 kPrinterMsgNetwork = 'prNt';
static const uint32 kPrinterMsgJobDone = 'prJd';


enum PrinterJobKind {
	kPrinterSearch,
	kPrinterAdd,
	kPrinterSetDefault,
	kPrinterRemove
};


// Finding and setting up printers waits for the print_server, the network and sometimes for the
// person, so it runs on a thread of its own.
struct PrinterJob {
	PrinterJobKind kind;
	PrinterEntry printer;
	BString driver;
	BMessenger target;
};


// Starts the job with a copy of it.
status_t StartPrinterJob(const PrinterJob& job);

// The printers in a message of a search.
void UnpackPrinters(const BMessage& message, std::vector<PrinterEntry>& printers);
void PackPrinters(const std::vector<PrinterEntry>& printers, BMessage& message);


#endif	// PRINTER_JOB_H
