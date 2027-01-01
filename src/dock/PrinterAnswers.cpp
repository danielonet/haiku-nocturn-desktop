/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PrinterAnswers.h"


// The sorts of network printer Haiku can print to. A printer that offers both is used through
// the first: the plain port takes the data as it is and has no address that can be wrong.
static const struct {
	const char* type;
	const char* transport;
} kKinds[] = {{"_pdl-datastream._tcp.local", kTransportJetDirect},
	{"_ipp._tcp.local", kTransportIpp}};
static const int32 kKindCount = sizeof(kKinds) / sizeof(kKinds[0]);

static const size_t kHeaderSize = 12;
static const uint16 kInternetClass = 1;
static const uint16 kClassMask = 0x7fff;
	// the top bit of the class tells a cache to forget older records
static const int32 kMaxPointers = 16;
static const int32 kMaxNameLength = 1024;
static const size_t kMaxRecords = 256;
	// of each sort: a flood of answers must not fill the memory
static const size_t kMaxQuestions = 16;
	// so many questions fit into one packet of an Ethernet


static uint16
ReadShort(const uint8* data)
{
	return static_cast<uint16>((data[0] << 8) | data[1]);
}


static void
AddShort(std::vector<uint8>& packet, uint16 value)
{
	packet.push_back(static_cast<uint8>(value >> 8));
	packet.push_back(static_cast<uint8>(value & 0xff));
}


static void
AddName(std::vector<uint8>& packet, const BString& name)
{
	std::vector<uint8> part;
	for (int32 i = 0; i <= name.Length(); i++) {
		if (i == name.Length() || name[i] == '.') {
			if (!part.empty() && part.size() < 64) {
				packet.push_back(static_cast<uint8>(part.size()));
				packet.insert(packet.end(), part.begin(), part.end());
			}
			part.clear();
			continue;
		}
		if (name[i] == '\\' && i + 1 < name.Length())
			i++;
		part.push_back(static_cast<uint8>(name[i]));
	}
	packet.push_back(0);
}


// The value of "key=value" when the entry has this key, in any case of letters.
static bool
TextValue(const BString& entry, const char* key, BString& value)
{
	BString start(key);
	start << "=";
	if (entry.ICompare(start, start.Length()) != 0)
		return false;
	entry.CopyInto(value, start.Length(), entry.Length() - start.Length());
	return true;
}


void
PrinterAnswers::GetQuestions(std::vector<PrinterQuestion>& questions) const
{
	questions.clear();
	PrinterQuestion question;
	for (int32 i = 0; i < kKindCount; i++) {
		question.name = kKinds[i].type;
		question.type = kPointerRecord;
		questions.push_back(question);
	}
	for (size_t i = 0; i < fServices.size(); i++) {
		const Service& service = fServices[i];
		question.name = service.name;
		if (!service.hasServer) {
			question.type = kServerRecord;
			questions.push_back(question);
		} else if (_AddressOf(service.host).Length() == 0) {
			question.name = service.host;
			question.type = kAddressRecord;
			questions.push_back(question);
		}
		if (!service.hasText) {
			question.name = service.name;
			question.type = kTextRecord;
			questions.push_back(question);
		}
	}
	if (questions.size() > kMaxQuestions)
		questions.resize(kMaxQuestions);
}


void
PrinterAnswers::BuildQuery(const std::vector<PrinterQuestion>& questions,
	std::vector<uint8>& packet)
{
	packet.assign(kHeaderSize, 0);
	packet[4] = static_cast<uint8>(questions.size() >> 8);
	packet[5] = static_cast<uint8>(questions.size() & 0xff);
	for (size_t i = 0; i < questions.size(); i++) {
		AddName(packet, questions[i].name);
		AddShort(packet, questions[i].type);
		AddShort(packet, kInternetClass);
	}
}


bool
PrinterAnswers::AddPacket(const uint8* packet, size_t size)
{
	// the top bit of the third byte marks an answer
	if (size < kHeaderSize || (packet[2] & 0x80) == 0)
		return false;

	size_t offset = kHeaderSize;
	BString name;
	int32 questions = ReadShort(packet + 4);
	for (int32 i = 0; i < questions; i++) {
		if (!_ReadName(packet, size, offset, name) || offset + 4 > size)
			return false;
		offset += 4;
	}

	int32 records = ReadShort(packet + 6) + ReadShort(packet + 8) + ReadShort(packet + 10);
	for (int32 i = 0; i < records; i++) {
		if (!_ReadName(packet, size, offset, name) || offset + 10 > size)
			return false;
		const uint8* header = packet + offset;
		uint16 type = ReadShort(header);
		uint16 recordClass = ReadShort(header + 2) & kClassMask;
		// a time to live of zero says that the record is gone
		bool gone = ReadShort(header + 4) == 0 && ReadShort(header + 6) == 0;
		size_t length = ReadShort(header + 8);
		offset += 10;
		if (length > size - offset)
			return false;

		const uint8* data = packet + offset;
		size_t dataOffset = offset;
		offset += length;
		if (recordClass != kInternetClass || gone)
			continue;

		switch (type) {
			case kPointerRecord:
			{
				BString target;
				if (!_ReadName(packet, size, dataOffset, target))
					return false;
				_ServiceFor(target);
				break;
			}

			case kServerRecord:
			{
				if (length < 7)
					return false;
				dataOffset += 6;
				BString host;
				if (!_ReadName(packet, size, dataOffset, host))
					return false;
				Service* service = _ServiceFor(name);
				if (service != NULL) {
					service->host = host;
					service->port = ReadShort(data + 4);
					service->hasServer = true;
				}
				break;
			}

			case kTextRecord:
			{
				Service* service = _ServiceFor(name);
				if (service != NULL)
					_ReadText(*service, data, length);
				break;
			}

			case kAddressRecord:
			{
				if (length != 4 || fHosts.size() >= kMaxRecords
					|| _AddressOf(name).Length() > 0)
					break;
				Host host;
				host.name = name;
				host.address << static_cast<int32>(data[0]) << "."
					<< static_cast<int32>(data[1]) << "." << static_cast<int32>(data[2]) << "."
					<< static_cast<int32>(data[3]);
				fHosts.push_back(host);
				break;
			}
		}
	}
	return true;
}


void
PrinterAnswers::GetPrinters(std::vector<PrinterEntry>& printers) const
{
	printers.clear();
	for (int32 kind = 0; kind < kKindCount; kind++) {
		for (size_t i = 0; i < fServices.size(); i++) {
			const Service& service = fServices[i];
			if (service.kind != kind || !service.hasServer || service.port == 0)
				continue;
			BString address = _AddressOf(service.host);
			if (address.Length() == 0)
				continue;

			PrinterEntry printer;
			printer.name = _FirstPart(service.name);
			printer.transport = kKinds[kind].transport;
			printer.detail = service.place.Length() > 0 ? service.place : service.model;
			if (printer.detail == printer.name)
				printer.detail = "";
			printer.formats = service.formats;
			if (printer.transport == kTransportIpp) {
				printer.address << "http://" << address << ":" << static_cast<int32>(service.port)
					<< "/" << service.path;
			} else
				printer.address << address << ":" << static_cast<int32>(service.port);

			// a printer has the same name for each way to print to it
			bool known = false;
			for (size_t k = 0; k < printers.size() && !known; k++)
				known = printers[k].name == printer.name;
			if (!known)
				printers.push_back(printer);
		}
	}
}


bool
PrinterAnswers::_ReadName(const uint8* packet, size_t size, size_t& offset, BString& name)
{
	name = "";
	size_t position = offset;
	int32 pointers = 0;
	while (position < size) {
		uint8 length = packet[position];
		if (length == 0) {
			if (pointers == 0)
				offset = position + 1;
			return true;
		}
		if ((length & 0xc0) == 0xc0) {
			// the rest of the name is at an earlier place of the packet
			if (position + 1 >= size || pointers >= kMaxPointers)
				return false;
			if (pointers == 0)
				offset = position + 2;
			pointers++;
			position = ReadShort(packet + position) & 0x3fff;
			continue;
		}
		if ((length & 0xc0) != 0 || length >= size - position
			|| name.Length() > kMaxNameLength)
			return false;
		if (name.Length() > 0)
			name << ".";
		for (size_t i = position + 1; i <= position + length; i++) {
			char character = static_cast<char>(packet[i]);
			if (character == '.' || character == '\\')
				name << "\\";
			// control characters are nothing for a name that is shown and becomes a folder
			if (packet[i] < ' ' || packet[i] == 0x7f)
				character = '?';
			name.Append(character, 1);
		}
		position += length + 1;
	}
	return false;
}


BString
PrinterAnswers::_FirstPart(const BString& name)
{
	BString part;
	for (int32 i = 0; i < name.Length() && name[i] != '.'; i++) {
		if (name[i] == '\\' && i + 1 < name.Length())
			i++;
		part.Append(name[i], 1);
	}
	return part;
}


int32
PrinterAnswers::_KindOf(const BString& name)
{
	for (int32 i = 0; i < kKindCount; i++) {
		BString end(".");
		end << kKinds[i].type;
		int32 start = name.Length() - end.Length();
		if (start > 0 && name.IFindLast(end) == start)
			return i;
	}
	return -1;
}


// The service with this name, made when it is new. NULL when the name is not one of a printer. The
// pointer is good until the next call.
PrinterAnswers::Service*
PrinterAnswers::_ServiceFor(const BString& name)
{
	for (size_t i = 0; i < fServices.size(); i++) {
		if (fServices[i].name.ICompare(name) == 0)
			return &fServices[i];
	}
	int32 kind = _KindOf(name);
	if (kind < 0 || fServices.size() >= kMaxRecords)
		return NULL;

	Service service;
	service.name = name;
	service.kind = kind;
	service.port = 0;
	service.hasServer = false;
	service.hasText = false;
	service.path = "ipp/print";
		// where printers of today answer, for one that does not tell
	fServices.push_back(service);
	return &fServices.back();
}


void
PrinterAnswers::_ReadText(Service& service, const uint8* text, size_t size)
{
	service.hasText = true;
	size_t offset = 0;
	while (offset < size) {
		size_t length = text[offset];
		offset++;
		if (length > size - offset)
			return;
		BString entry;
		for (size_t i = offset; i < offset + length; i++) {
			if (text[i] >= ' ' && text[i] != 0x7f)
				entry.Append(static_cast<char>(text[i]), 1);
		}
		offset += length;

		BString value;
		if (TextValue(entry, "ty", value))
			service.model = value;
		else if (TextValue(entry, "note", value))
			service.place = value;
		else if (TextValue(entry, "pdl", value))
			service.formats = value;
		else if (TextValue(entry, "rp", value)) {
			while (value.Length() > 0 && value[0] == '/')
				value.Remove(0, 1);
			service.path = value;
		}
	}
}


BString
PrinterAnswers::_AddressOf(const BString& host) const
{
	for (size_t i = 0; i < fHosts.size(); i++) {
		if (fHosts[i].name.ICompare(host) == 0)
			return fHosts[i].address;
	}
	return "";
}
