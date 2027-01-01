/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PRINTER_ENTRY_H
#define PRINTER_ENTRY_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


// the names of Haiku's print transport add-ons that the Printers panel uses
static const char* const kTransportUsb = "USB Port";
static const char* const kTransportParallel = "Parallel Port";
static const char* const kTransportJetDirect = "HP JetDirect";
static const char* const kTransportIpp = "IPP";


// One printer: one that is set up in Haiku, or one that was found on a port or in the network.
struct PrinterEntry {
	PrinterEntry()
		:
		waiting(0),
		failed(0)
	{
	}

	BString name;
	BString transport;
	BString address;
		// what the transport add-on needs to reach the printer
	BString detail;
		// the model or the place, when the printer tells it
	BString formats;
		// the document formats it understands, as MIME types with commas between them
	int32 waiting;
	int32 failed;
		// documents in its queue, for a printer that is set up
};


// What the printer glyph in the top bar shows.
struct PrinterStatus {
	PrinterStatus()
		:
		count(0),
		waiting(0),
		failed(0)
	{
	}

	int32 count;
	int32 waiting;
	int32 failed;
};


// "USB", "Parallel port" or "Network", and the name of the add-on for any other transport.
BString PrinterConnection(const BString& transport);

// The second line of a printer that is set up: what its queue does, or how it is connected.
BString PrinterStateText(const PrinterEntry& printer, bool isDefault);

// The second line of a printer that was found.
BString PrinterFoundText(const PrinterEntry& printer);

// The installed driver for a printer that tells its formats. Empty when none of the formats has a
// driver of its own, or when the printer does not tell them: then the person has to choose.
BString PrinterDriverFor(const BString& formats, const std::vector<BString>& drivers);

// A name for a new printer that can be a folder name and that no other printer has.
BString PrinterUniqueName(const BString& wanted, const std::vector<PrinterEntry>& printers);

// Whether a printer that was found is one of those that are set up already.
bool PrinterIsSetUp(const PrinterEntry& found, const std::vector<PrinterEntry>& printers);

PrinterStatus PrinterStatusFor(const std::vector<PrinterEntry>& printers);


#endif	// PRINTER_ENTRY_H
