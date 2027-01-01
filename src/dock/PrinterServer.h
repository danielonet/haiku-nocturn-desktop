/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PRINTER_SERVER_H
#define PRINTER_SERVER_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>

#include "PrinterEntry.h"


// Haiku keeps each printer that is set up as a folder with attributes, and its print_server does
// the work. The first two functions only read files and are quick. The others ask the
// print_server and wait for its answer, so they are for a thread of their own, never for the
// thread of a window.

// The printers that are set up, with what is in their queues, sorted by name. `folder` is for the
// tests: NULL is the folder of the user.
void ReadPrinters(std::vector<PrinterEntry>& printers, const char* folder = NULL);

// The names of the printer drivers that are installed, without the one that only previews.
void ListPrinterDrivers(std::vector<BString>& drivers);

// Empty when there is no default printer. An error when the print_server does not answer.
status_t GetDefaultPrinter(BString& name);

// The printers on the USB and parallel ports, and those a CUPS server announces.
void ListPrinterPorts(std::vector<PrinterEntry>& printers);

// Sets up a printer and makes it the default. The driver can open a window of its own, and this
// waits until the person has closed it. `name` is the name the printer got.
status_t AddPrinter(const PrinterEntry& printer, const BString& driver, BString& name);

status_t SetDefaultPrinter(const BString& name);

// Fails while documents are in the queue of the printer.
status_t RemovePrinter(const BString& name);


#endif	// PRINTER_SERVER_H
