/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the logic behind the Printers panel: the texts, the choice of a driver, the packets of
// the network search and the folders of the printers that are set up: `make test`, then
// ./PrinterTest. It asks neither the print_server nor the network.


#include <stdlib.h>
#include <string.h>

#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <NodeInfo.h>
#include <Path.h>

#include <print/pr_server.h>

#include "PrinterAnswers.h"
#include "PrinterEntry.h"
#include "PrinterServer.h"

#include "NocturneTest.h"


static const char* const kRawType = "_pdl-datastream._tcp.local";
static const char* const kIppType = "_ipp._tcp.local";


static PrinterEntry
MakePrinter(const char* name, const char* transport, const char* address)
{
	PrinterEntry printer;
	printer.name = name;
	printer.transport = transport;
	printer.address = address;
	return printer;
}


// Writes the answer of a printer, record by record.
class AnswerPacket {
public:
	AnswerPacket()
		:
		fPacket(12, 0)
	{
		fPacket[2] = 0x84;
	}

	void
	AddPointer(const char* type, const char* label)
	{
		_Begin(NULL, type, PrinterAnswers::kPointerRecord);
		_Name(label, type);
		_End();
	}

	void
	AddServer(const char* label, const char* type, uint16 port, const char* host)
	{
		_Begin(label, type, PrinterAnswers::kServerRecord);
		_Short(0);
		_Short(0);
		_Short(port);
		_Name(NULL, host);
		_End();
	}

	void
	AddText(const char* label, const char* type, const char* const* entries, int32 count)
	{
		_Begin(label, type, PrinterAnswers::kTextRecord);
		for (int32 i = 0; i < count; i++)
			_Label(entries[i]);
		_End();
	}

	void
	AddAddress(const char* host, uint8 last)
	{
		_Begin(NULL, host, PrinterAnswers::kAddressRecord);
		fPacket.push_back(192);
		fPacket.push_back(168);
		fPacket.push_back(1);
		fPacket.push_back(last);
		_End();
	}

	// A pointer record whose name points back to itself.
	void
	AddLoop()
	{
		_Begin(NULL, kRawType, PrinterAnswers::kPointerRecord);
		_Short(0xc000 | static_cast<uint16>(fPacket.size()));
		_End();
	}

	std::vector<uint8>&
	Packet()
	{
		return fPacket;
	}

private:
	void
	_Short(uint16 value)
	{
		fPacket.push_back(value >> 8);
		fPacket.push_back(value & 0xff);
	}

	void
	_Label(const char* label)
	{
		fPacket.push_back(strlen(label));
		fPacket.insert(fPacket.end(), label, label + strlen(label));
	}

	// The label is one part, dots included; the rest is split at its dots.
	void
	_Name(const char* label, const char* rest)
	{
		if (label != NULL)
			_Label(label);
		BString name(rest);
		while (name.Length() > 0) {
			int32 dot = name.FindFirst(".");
			BString part;
			name.CopyInto(part, 0, dot < 0 ? name.Length() : dot);
			_Label(part.String());
			name.Remove(0, part.Length() + 1);
		}
		fPacket.push_back(0);
	}

	void
	_Begin(const char* label, const char* rest, uint16 type)
	{
		_Name(label, rest);
		_Short(type);
		_Short(0x8001);
		_Short(0);
		_Short(120);
		_Short(0);
		fDataStart = fPacket.size();
	}

	void
	_End()
	{
		size_t length = fPacket.size() - fDataStart;
		fPacket[fDataStart - 2] = length >> 8;
		fPacket[fDataStart - 1] = length & 0xff;
		fPacket[7]++;
	}

private:
	std::vector<uint8> fPacket;
	size_t fDataStart;
};


static bool
Add(PrinterAnswers& answers, AnswerPacket& packet)
{
	return answers.AddPacket(&packet.Packet()[0], packet.Packet().size());
}


static void
TestTexts()
{
	NOCTURNE_CHECK_STRING(PrinterConnection("USB Port").String(), "USB");
	NOCTURNE_CHECK_STRING(PrinterConnection("HP JetDirect").String(), "Network");
	NOCTURNE_CHECK_STRING(PrinterConnection("IPP").String(), "Network");
	NOCTURNE_CHECK_STRING(PrinterConnection("Print To File").String(), "Print To File");

	PrinterEntry printer = MakePrinter("Office", kTransportUsb, "123");
	NOCTURNE_CHECK_STRING(PrinterStateText(printer, true).String(),
		"Default printer \xc2\xb7 USB");
	NOCTURNE_CHECK_STRING(PrinterStateText(printer, false).String(), "Click to use \xc2\xb7 USB");
	printer.waiting = 1;
	NOCTURNE_CHECK_STRING(PrinterStateText(printer, true).String(), "Printing, 1 document");
	printer.waiting = 3;
	NOCTURNE_CHECK_STRING(PrinterStateText(printer, true).String(), "Printing, 3 documents");
	printer.failed = 1;
	NOCTURNE_CHECK_STRING(PrinterStateText(printer, true).String(), "1 document failed");

	// the Preview printer has no transport
	NOCTURNE_CHECK_STRING(PrinterStateText(MakePrinter("Preview", "", ""), false).String(),
		"Click to use");

	printer.detail = "Second floor";
	NOCTURNE_CHECK_STRING(PrinterFoundText(printer).String(), "USB \xc2\xb7 Second floor");

	std::vector<PrinterEntry> printers;
	NOCTURNE_CHECK(PrinterStatusFor(printers).count == 0);
	printers.push_back(printer);
	printers.push_back(printer);
	PrinterStatus status = PrinterStatusFor(printers);
	NOCTURNE_CHECK(status.count == 2 && status.waiting == 6 && status.failed == 2);
}


static void
TestDriver()
{
	std::vector<BString> drivers;
	drivers.push_back("Gutenprint");
	drivers.push_back("PCL5 Compatible");
	drivers.push_back("PCL6 Compatible");
	drivers.push_back("PS Compatible");

	NOCTURNE_CHECK_STRING(PrinterDriverFor("application/postscript,application/vnd.hp-PCLXL",
		drivers).String(), "PCL6 Compatible");
	NOCTURNE_CHECK_STRING(PrinterDriverFor("application/vnd.hp-pcl, application/postscript",
		drivers).String(), "PS Compatible");
	NOCTURNE_CHECK_STRING(PrinterDriverFor("image/urf,application/vnd.hp-PCL", drivers).String(),
		"PCL5 Compatible");
	NOCTURNE_CHECK_STRING(PrinterDriverFor("image/urf,application/pdf", drivers).String(), "");
	NOCTURNE_CHECK_STRING(PrinterDriverFor("", drivers).String(), "");

	// PCLXL alone is not PCL 5, and a driver that is not installed is not chosen
	drivers.erase(drivers.begin() + 2);
	NOCTURNE_CHECK_STRING(PrinterDriverFor("application/vnd.hp-PCLXL", drivers).String(), "");
}


static void
TestUniqueName()
{
	std::vector<PrinterEntry> printers;
	NOCTURNE_CHECK_STRING(PrinterUniqueName("Office", printers).String(), "Office");
	NOCTURNE_CHECK_STRING(PrinterUniqueName(" A/B ", printers).String(), "A-B");
	NOCTURNE_CHECK_STRING(PrinterUniqueName("", printers).String(), "Printer");
	NOCTURNE_CHECK_STRING(PrinterUniqueName("..", printers).String(), "Printer");
	printers.push_back(MakePrinter("Office", kTransportUsb, "1"));
	printers.push_back(MakePrinter("Office 2", kTransportUsb, "2"));
	NOCTURNE_CHECK_STRING(PrinterUniqueName("Office", printers).String(), "Office 3");

	// a long name is cut, and not inside a character of two bytes
	BString longName("x");
	for (int32 i = 0; i < 100; i++)
		longName << "\xc3\xa9";
	BString cut = PrinterUniqueName(longName, printers);
	NOCTURNE_CHECK(cut.Length() == 99);

	NOCTURNE_CHECK(PrinterIsSetUp(MakePrinter("Other name", kTransportUsb, "1"), printers));
	NOCTURNE_CHECK(!PrinterIsSetUp(MakePrinter("Office", kTransportUsb, "3"), printers));
	NOCTURNE_CHECK(!PrinterIsSetUp(MakePrinter("Office", kTransportIpp, "1"), printers));
}


static void
TestQuery()
{
	PrinterAnswers answers;
	std::vector<PrinterQuestion> questions;
	answers.GetQuestions(questions);
	NOCTURNE_CHECK(questions.size() == 2);
	NOCTURNE_CHECK_STRING(questions[0].name.String(), kRawType);

	std::vector<uint8> packet;
	PrinterAnswers::BuildQuery(questions, packet);
	// the header, the two names with a length before each part and a zero, type and class
	NOCTURNE_CHECK(packet.size() == 12 + strlen(kRawType) + 2 + 4 + strlen(kIppType) + 2 + 4);
	NOCTURNE_CHECK(packet[5] == 2);
	NOCTURNE_CHECK(packet[12] == 15 && packet[13] == '_');
	// a query, such as the own one that comes back, is not an answer
	NOCTURNE_CHECK(!answers.AddPacket(&packet[0], packet.size()));
}


static void
TestAnswers()
{
	static const char* const kRawText[] = {"txtvers=1", "TY=Brother HL-L2350DW",
		"note=Second floor", "pdl=application/vnd.hp-PCL,application/vnd.hp-PCLXL"};
	static const char* const kIppText[] = {"rp=/printers/Color", "ty=HP Color"};

	AnswerPacket packet;
	packet.AddPointer(kRawType, "Brother v1.2");
	packet.AddServer("Brother v1.2", kRawType, 9100, "brother.local");
	packet.AddText("Brother v1.2", kRawType, kRawText, 4);
	packet.AddAddress("BROTHER.local", 20);
	// the same printer over IPP, and one that has only IPP
	packet.AddServer("Brother v1.2", kIppType, 631, "brother.local");
	packet.AddServer("Color", kIppType, 631, "cups.local");
	packet.AddText("Color", kIppType, kIppText, 2);
	packet.AddAddress("cups.local", 5);
	// something else that answers
	packet.AddServer("Files", "_smb._tcp.local", 445, "brother.local");

	PrinterAnswers answers;
	NOCTURNE_CHECK(Add(answers, packet));
	std::vector<PrinterEntry> printers;
	answers.GetPrinters(printers);
	NOCTURNE_CHECK(printers.size() == 2);
	if (printers.size() != 2)
		return;
	NOCTURNE_CHECK_STRING(printers[0].name.String(), "Brother v1.2");
	NOCTURNE_CHECK_STRING(printers[0].transport.String(), kTransportJetDirect);
	NOCTURNE_CHECK_STRING(printers[0].address.String(), "192.168.1.20:9100");
	NOCTURNE_CHECK_STRING(printers[0].detail.String(), "Second floor");
	NOCTURNE_CHECK_STRING(printers[0].formats.String(),
		"application/vnd.hp-PCL,application/vnd.hp-PCLXL");
	NOCTURNE_CHECK_STRING(printers[1].name.String(), "Color");
	NOCTURNE_CHECK_STRING(printers[1].transport.String(), kTransportIpp);
	NOCTURNE_CHECK_STRING(printers[1].address.String(),
		"http://192.168.1.5:631/printers/Color");
	NOCTURNE_CHECK_STRING(printers[1].detail.String(), "HP Color");
}


// A printer that answers in pieces is asked for what is missing and only then shown.
static void
TestMissingParts()
{
	PrinterAnswers answers;
	std::vector<PrinterEntry> printers;
	std::vector<PrinterQuestion> questions;

	AnswerPacket pointer;
	pointer.AddPointer(kRawType, "A.B");
	NOCTURNE_CHECK(Add(answers, pointer));
	answers.GetPrinters(printers);
	NOCTURNE_CHECK(printers.empty());
	answers.GetQuestions(questions);
	NOCTURNE_CHECK(questions.size() == 4);
	NOCTURNE_CHECK(questions[2].type == PrinterAnswers::kServerRecord);
	NOCTURNE_CHECK_STRING(questions[2].name.String(), "A\\.B._pdl-datastream._tcp.local");

	// the dot inside the name stays inside its part of the question
	std::vector<PrinterQuestion> one(1, questions[2]);
	std::vector<uint8> query;
	PrinterAnswers::BuildQuery(one, query);
	NOCTURNE_CHECK(query[12] == 3 && memcmp(&query[13], "A.B", 3) == 0);

	AnswerPacket server;
	server.AddServer("A.B", kRawType, 9100, "ab.local");
	NOCTURNE_CHECK(Add(answers, server));
	answers.GetQuestions(questions);
	NOCTURNE_CHECK(questions[2].type == PrinterAnswers::kAddressRecord);
	NOCTURNE_CHECK_STRING(questions[2].name.String(), "ab.local");

	AnswerPacket address;
	address.AddAddress("ab.local", 7);
	NOCTURNE_CHECK(Add(answers, address));
	answers.GetPrinters(printers);
	NOCTURNE_CHECK(printers.size() == 1 && printers[0].name == "A.B");
}


static void
TestBrokenPackets()
{
	PrinterAnswers answers;
	AnswerPacket loop;
	loop.AddLoop();
	NOCTURNE_CHECK(!Add(answers, loop));

	static const char* const kText[] = {"ty=Printer"};
	AnswerPacket whole;
	whole.AddPointer(kRawType, "Printer");
	whole.AddServer("Printer", kRawType, 9100, "printer.local");
	whole.AddText("Printer", kRawType, kText, 1);
	whole.AddAddress("printer.local", 9);
	std::vector<uint8>& packet = whole.Packet();
	// cut anywhere, it is refused and nothing is read behind its end
	for (size_t size = 0; size < packet.size(); size++) {
		std::vector<uint8> part(packet.begin(), packet.begin() + size);
		part.push_back(0);
		NOCTURNE_CHECK(!answers.AddPacket(&part[0], size));
	}
	// any byte can be wrong
	for (size_t i = 0; i < packet.size(); i++) {
		for (int32 value = 0; value < 256; value += 51) {
			std::vector<uint8> wrong(packet);
			wrong[i] = value;
			answers.AddPacket(&wrong[0], wrong.size());
		}
	}
	std::vector<PrinterEntry> printers;
	answers.GetPrinters(printers);
	for (size_t i = 0; i < printers.size(); i++) {
		NOCTURNE_CHECK(printers[i].name.FindFirst("\n") < 0);
		NOCTURNE_CHECK(printers[i].address.Length() > 0);
	}
}


static void
MakePrinterFolder(BDirectory& parent, const char* name, const char* state, BDirectory& folder)
{
	parent.CreateDirectory(name, &folder);
	BNodeInfo(&folder).SetType(PSRV_PRINTER_FILETYPE);
	BString value(name);
	folder.WriteAttrString(PSRV_PRINTER_ATTR_PRT_NAME, &value);
	value = kTransportUsb;
	folder.WriteAttrString(PSRV_PRINTER_ATTR_TRANSPORT, &value);
	value = "serial number";
	folder.WriteAttrString(PSRV_PRINTER_ATTR_TRANSPORT_ADDR, &value);
	value = state;
	folder.WriteAttrString(PSRV_PRINTER_ATTR_STATE, &value);
}


static void
MakeDocument(BDirectory& folder, const char* name, const char* status)
{
	BFile file;
	folder.CreateFile(name, &file);
	BString value(status);
	file.WriteAttrString(PSRV_SPOOL_ATTR_STATUS, &value);
}


static void
TestReadPrinters()
{
	char path[] = "/tmp/nocturne-printers.XXXXXX";
	if (mkdtemp(path) == NULL) {
		NOCTURNE_CHECK(false);
		return;
	}
	{
		BDirectory parent(path);
		BDirectory folder;
		MakePrinterFolder(parent, "Second", "free", folder);
		MakeDocument(folder, "one", PSRV_JOB_STATUS_WAITING);
		MakeDocument(folder, "two", PSRV_JOB_STATUS_PROCESSING);
		MakeDocument(folder, "three", PSRV_JOB_STATUS_FAILED);
		MakeDocument(folder, "four", PSRV_JOB_STATUS_COMPLETED);
		MakePrinterFolder(parent, "first", "free", folder);
		// one that is being set up, and a folder that is no printer
		MakePrinterFolder(parent, "New", "", folder);
		parent.CreateDirectory("Other", &folder);
	}

	std::vector<PrinterEntry> printers;
	ReadPrinters(printers, path);
	NOCTURNE_CHECK(printers.size() == 2);
	if (printers.size() == 2) {
		NOCTURNE_CHECK_STRING(printers[0].name.String(), "first");
		NOCTURNE_CHECK_STRING(printers[0].transport.String(), kTransportUsb);
		NOCTURNE_CHECK_STRING(printers[0].address.String(), "serial number");
		NOCTURNE_CHECK(printers[0].waiting == 0 && printers[0].failed == 0);
		NOCTURNE_CHECK_STRING(printers[1].name.String(), "Second");
		NOCTURNE_CHECK(printers[1].waiting == 2 && printers[1].failed == 1);
	}

	BString command("rm -rf '");
	command << path << "'";
	system(command.String());

	ReadPrinters(printers, path);
	NOCTURNE_CHECK(printers.empty());
}


int
main()
{
	TestTexts();
	TestDriver();
	TestUniqueName();
	TestQuery();
	TestAnswers();
	TestMissingParts();
	TestBrokenPackets();
	TestReadPrinters();
	return NocturneTestResult();
}
