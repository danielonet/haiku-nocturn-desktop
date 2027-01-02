/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PrinterEntry.h"


// the longest name that leaves room for a number, in bytes
static const int32 kMaxNameLength = 100;


static bool
HasFormat(const BString& formats, const char* format)
{
	// the commas at both ends keep "application/vnd.hp-PCL" from matching "...PCLXL"
	BString list(",");
	list << formats << ",";
	list.RemoveAll(" ");
	BString wanted(",");
	wanted << format << ",";
	return list.IFindFirst(wanted) >= 0;
}


static bool
NameTaken(const BString& name, const std::vector<PrinterEntry>& printers)
{
	for (size_t i = 0; i < printers.size(); i++) {
		if (printers[i].name == name)
			return true;
	}
	return false;
}


BString
PrinterConnection(const BString& transport)
{
	if (transport == kTransportUsb)
		return "USB";
	if (transport == kTransportParallel)
		return "Parallel port";
	if (transport == kTransportJetDirect || transport == kTransportIpp || transport == "LPR")
		return "Network";
	return transport;
}


BString
PrinterStateText(const PrinterEntry& printer, bool isDefault)
{
	BString text;
	if (printer.failed > 0)
		text << printer.failed << (printer.failed == 1 ? " document" : " documents") << " failed";
	else if (printer.waiting > 0) {
		text << "Printing, " << printer.waiting
			<< (printer.waiting == 1 ? " document" : " documents");
	} else {
		text = isDefault ? "Default printer" : "Click to use";
		BString connection = PrinterConnection(printer.transport);
		if (connection.Length() > 0)
			text << " \xc2\xb7 " << connection;
	}
	return text;
}


BString
PrinterFoundText(const PrinterEntry& printer)
{
	BString text = PrinterConnection(printer.transport);
	if (printer.detail.Length() > 0)
		text << " \xc2\xb7 " << printer.detail;
	return text;
}


BString
PrinterDriverFor(const BString& formats, const std::vector<BString>& drivers)
{
	// the best one first: PCL 6 and PostScript print what Haiku draws at full resolution
	static const struct {
		const char* format;
		const char* driver;
	} kDrivers[] = {{"application/vnd.hp-PCLXL", "PCL6 Compatible"},
		{"application/postscript", "PS Compatible"},
		{"application/vnd.hp-PCL", "PCL5 Compatible"}};

	for (size_t i = 0; i < sizeof(kDrivers) / sizeof(kDrivers[0]); i++) {
		if (!HasFormat(formats, kDrivers[i].format))
			continue;
		for (size_t k = 0; k < drivers.size(); k++) {
			if (drivers[k] == kDrivers[i].driver)
				return drivers[k];
		}
	}
	return "";
}


BString
PrinterUniqueName(const BString& wanted, const std::vector<PrinterEntry>& printers)
{
	BString base(wanted);
	base.ReplaceAll("/", "-");
	base.Trim();
	if (base.Length() > kMaxNameLength) {
		// not in the middle of a UTF-8 character
		int32 length = kMaxNameLength;
		while (length > 0 && (base[length] & 0xc0) == 0x80)
			length--;
		base.Truncate(length);
	}
	if (base.Length() == 0 || base == "." || base == "..")
		base = "Printer";

	BString name(base);
	for (int32 number = 2; NameTaken(name, printers); number++) {
		name = base;
		name << " " << number;
	}
	return name;
}


bool
PrinterIsSetUp(const PrinterEntry& found, const std::vector<PrinterEntry>& printers)
{
	for (size_t i = 0; i < printers.size(); i++) {
		if (printers[i].transport == found.transport && printers[i].address == found.address)
			return true;
	}
	return false;
}


PrinterStatus
PrinterStatusFor(const std::vector<PrinterEntry>& printers)
{
	PrinterStatus status;
	status.count = static_cast<int32>(printers.size());
	for (size_t i = 0; i < printers.size(); i++) {
		status.waiting += printers[i].waiting;
		status.failed += printers[i].failed;
	}
	return status;
}
