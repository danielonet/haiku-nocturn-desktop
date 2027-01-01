/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PRINTER_ANSWERS_H
#define PRINTER_ANSWERS_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>

#include "PrinterEntry.h"


// One question of a multicast DNS packet: a name and the type of record that is wanted.
struct PrinterQuestion {
	BString name;
	uint16 type;
};


// Collects what the printers in the local network answer to a multicast DNS search (RFC 6762
// and 6763, also known as Bonjour) and makes printers of it. It only reads and writes packets, so
// it needs no network; PrinterSearch sends and receives them. The packets come from anyone in the
// network, so nothing in them is trusted.
//
// A name is kept as text with dots between its parts. A dot or a backslash inside a part has a
// backslash before it.
class PrinterAnswers {
public:
	static const uint16 kAddressRecord = 1;
	static const uint16 kPointerRecord = 12;
	static const uint16 kTextRecord = 16;
	static const uint16 kServerRecord = 33;

	// What to ask next: for all printers, and for what is still missing of those that answered.
	void GetQuestions(std::vector<PrinterQuestion>& questions) const;
	static void BuildQuery(const std::vector<PrinterQuestion>& questions,
		std::vector<uint8>& packet);

	// Returns false for a packet that is not an answer or that is broken. What could be read
	// before the broken part is kept.
	bool AddPacket(const uint8* packet, size_t size);

	// The printers that are known well enough to be used, each once.
	void GetPrinters(std::vector<PrinterEntry>& printers) const;

private:
	struct Service {
		BString name;
		int32 kind;
			// index of its type in the table of types
		BString host;
		uint16 port;
		bool hasServer;
		bool hasText;
		BString model;
		BString place;
		BString path;
		BString formats;
	};

	struct Host {
		BString name;
		BString address;
	};

	static bool _ReadName(const uint8* packet, size_t size, size_t& offset, BString& name);
	static BString _FirstPart(const BString& name);
	static int32 _KindOf(const BString& name);

	Service* _ServiceFor(const BString& name);
	void _ReadText(Service& service, const uint8* text, size_t size);
	BString _AddressOf(const BString& host) const;

private:
	std::vector<Service> fServices;
	std::vector<Host> fHosts;
};


#endif	// PRINTER_ANSWERS_H
