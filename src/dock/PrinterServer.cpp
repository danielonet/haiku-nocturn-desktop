/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PrinterServer.h"

#include <string.h>

#include <algorithm>

#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Messenger.h>
#include <Mime.h>
#include <Node.h>
#include <NodeInfo.h>
#include <OS.h>
#include <Path.h>
#include <Roster.h>

#include <print/pr_server.h>


static const bigtime_t kAnswerTimeout = 5000000;
	// how long the print_server is given for an answer that needs nobody at the keyboard
static const bigtime_t kRegisterTimeout = 5000000;
static const bigtime_t kRegisterInterval = 100000;


static bool
ComparePrinters(const PrinterEntry& first, const PrinterEntry& second)
{
	return first.name.ICompare(second.name) < 0;
}


static bool
CompareNames(const BString& first, const BString& second)
{
	return first.ICompare(second) < 0;
}


static status_t
FindPrintServer(BMessenger& server)
{
	// the launch_daemon starts the server when it is asked for
	server = BMessenger(PSRV_SIGNATURE_TYPE);
	if (server.IsValid())
		return B_OK;
	status_t status = be_roster->Launch(PSRV_SIGNATURE_TYPE);
	if (status != B_OK && status != B_ALREADY_RUNNING)
		return status;
	server = BMessenger(PSRV_SIGNATURE_TYPE);
	return server.IsValid() ? B_OK : B_ERROR;
}


// Sends a scripting message and returns the error the server answers with.
static status_t
Ask(const BMessenger& target, BMessage& message, BMessage& reply,
	bigtime_t timeout = kAnswerTimeout)
{
	status_t status = target.SendMessage(&message, &reply, kAnswerTimeout, timeout);
	if (status != B_OK)
		return status;
	int32 error;
	if (reply.FindInt32("error", &error) != B_OK)
		return B_ERROR;
	return error;
}


static void
CountDocuments(const BDirectory& folder, PrinterEntry& printer)
{
	BDirectory documents(folder);
	documents.Rewind();
	BEntry entry;
	while (documents.GetNextEntry(&entry) == B_OK) {
		BNode node(&entry);
		BString status;
		if (node.InitCheck() != B_OK
			|| node.ReadAttrString(PSRV_SPOOL_ATTR_STATUS, &status) != B_OK)
			continue;
		if (status == PSRV_JOB_STATUS_WAITING || status == PSRV_JOB_STATUS_PROCESSING)
			printer.waiting++;
		else if (status == PSRV_JOB_STATUS_FAILED)
			printer.failed++;
	}
}


void
ReadPrinters(std::vector<PrinterEntry>& printers, const char* folder)
{
	printers.clear();
	BPath path(folder);
	if (folder == NULL && find_directory(B_USER_PRINTERS_DIRECTORY, &path) != B_OK)
		return;

	BDirectory directory(path.Path());
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		if (!entry.IsDirectory())
			continue;
		BDirectory node(&entry);
		char type[B_MIME_TYPE_LENGTH];
		BString state;
		// a printer is "free" once its driver is set up
		if (node.InitCheck() != B_OK || BNodeInfo(&node).GetType(type) != B_OK
			|| strcmp(type, PSRV_PRINTER_FILETYPE) != 0
			|| node.ReadAttrString(PSRV_PRINTER_ATTR_STATE, &state) != B_OK || state != "free")
			continue;

		PrinterEntry printer;
		if (node.ReadAttrString(PSRV_PRINTER_ATTR_PRT_NAME, &printer.name) != B_OK)
			continue;
		node.ReadAttrString(PSRV_PRINTER_ATTR_TRANSPORT, &printer.transport);
		node.ReadAttrString(PSRV_PRINTER_ATTR_TRANSPORT_ADDR, &printer.address);
		CountDocuments(node, printer);
		printers.push_back(printer);
	}
	std::sort(printers.begin(), printers.end(), ComparePrinters);
}


void
ListPrinterDrivers(std::vector<BString>& drivers)
{
	static const directory_which kFolders[] = {B_USER_NONPACKAGED_ADDONS_DIRECTORY,
		B_USER_ADDONS_DIRECTORY, B_SYSTEM_NONPACKAGED_ADDONS_DIRECTORY,
		B_SYSTEM_ADDONS_DIRECTORY};

	drivers.clear();
	for (size_t i = 0; i < sizeof(kFolders) / sizeof(kFolders[0]); i++) {
		BPath path;
		if (find_directory(kFolders[i], &path) != B_OK || path.Append("Print") != B_OK)
			continue;
		BDirectory directory(path.Path());
		BEntry entry;
		while (directory.GetNextEntry(&entry, true) == B_OK) {
			char name[B_FILE_NAME_LENGTH];
			char type[B_MIME_TYPE_LENGTH];
			BNode node(&entry);
			if (!entry.IsFile() || entry.GetName(name) != B_OK
				|| BNodeInfo(&node).GetType(type) != B_OK
				|| strcasecmp(type, B_APP_MIME_TYPE) != 0 || strcmp(name, "Preview") == 0)
				continue;
			// a driver of the user hides the one of the system with the same name
			if (std::find(drivers.begin(), drivers.end(), BString(name)) == drivers.end())
				drivers.push_back(name);
		}
	}
	std::sort(drivers.begin(), drivers.end(), CompareNames);
}


status_t
GetDefaultPrinter(BString& name)
{
	name = "";
	BMessenger server;
	status_t status = FindPrintServer(server);
	if (status != B_OK)
		return status;
	BMessage message(B_GET_PROPERTY);
	message.AddSpecifier("ActivePrinter");
	BMessage reply;
	status = Ask(server, message, reply);
	if (status == B_OK)
		reply.FindString("result", &name);
	return status;
}


void
ListPrinterPorts(std::vector<PrinterEntry>& printers)
{
	static const char* const kTransports[]
		= {kTransportUsb, kTransportParallel, kTransportIpp};

	printers.clear();
	BMessenger server;
	if (FindPrintServer(server) != B_OK)
		return;
	for (size_t i = 0; i < sizeof(kTransports) / sizeof(kTransports[0]); i++) {
		BMessage message(B_GET_PROPERTY);
		message.AddSpecifier("Transport", kTransports[i]);
		BMessage reply;
		BMessenger transport;
		if (Ask(server, message, reply) != B_OK
			|| reply.FindMessenger("result", &transport) != B_OK)
			continue;
		message.MakeEmpty();
		message.what = B_GET_PROPERTY;
		message.AddSpecifier("Ports");
		if (Ask(transport, message, reply) != B_OK)
			continue;

		PrinterEntry printer;
		printer.transport = kTransports[i];
		for (int32 k = 0; reply.FindString("port_id", k, &printer.address) == B_OK; k++) {
			// the parallel ports have no names
			if (reply.FindString("port_name", k, &printer.name) != B_OK
				|| printer.name.Trim().Length() == 0) {
				printer.name = printer.transport == kTransportUsb
					? BString("USB printer") : printer.address;
			}
			printers.push_back(printer);
		}
	}
}


status_t
AddPrinter(const PrinterEntry& printer, const BString& driver, BString& name)
{
	name = printer.name;
	BMessenger server;
	status_t status = FindPrintServer(server);
	if (status != B_OK)
		return status;

	std::vector<PrinterEntry> printers;
	ReadPrinters(printers);
	name = PrinterUniqueName(printer.name, printers);
	BMessage message(B_CREATE_PROPERTY);
	message.AddSpecifier("Printer");
	message.AddString("name", name);
	message.AddString("driver", driver);
	message.AddString("transport", printer.transport);
	message.AddString("config", printer.address);
	BMessage reply;
	// no time limit: the driver can ask the person for the model or the quality
	status = Ask(server, message, reply, B_INFINITE_TIMEOUT);
	if (status != B_OK)
		return status;

	// The server notices the new printer a moment after it has answered. Asked too early to make it
	// the default, it would forget the default it has and still answer that all is well.
	bigtime_t end = system_time() + kRegisterTimeout;
	while (system_time() < end) {
		message.MakeEmpty();
		message.what = B_GET_PROPERTY;
		message.AddSpecifier("Printer", name.String());
		if (Ask(server, message, reply) == B_OK)
			return SetDefaultPrinter(name);
		snooze(kRegisterInterval);
	}
	return B_TIMED_OUT;
}


status_t
SetDefaultPrinter(const BString& name)
{
	BMessenger server;
	status_t status = FindPrintServer(server);
	if (status != B_OK)
		return status;
	BMessage message(B_SET_PROPERTY);
	message.AddSpecifier("ActivePrinter");
	message.AddString("data", name);
	BMessage reply;
	return Ask(server, message, reply);
}


status_t
RemovePrinter(const BString& name)
{
	BMessenger server;
	status_t status = FindPrintServer(server);
	if (status != B_OK)
		return status;
	BMessage message(B_DELETE_PROPERTY);
	message.AddSpecifier("Printer", name.String());
	BMessage reply;
	return Ask(server, message, reply);
}
