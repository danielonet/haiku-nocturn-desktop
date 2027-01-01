/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PrinterJob.h"

#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <OS.h>

#include "NocturneLog.h"
#include "PrinterAnswers.h"
#include "PrinterServer.h"


// the group and the port of multicast DNS
static const char* const kSearchGroup = "224.0.0.251";
static const uint16 kSearchPort = 5353;
static const int32 kSearchRounds = 3;
static const bigtime_t kSearchRoundTime = 1000000;
static const size_t kPacketSize = 9000;
	// the largest packet multicast DNS allows


// Sends the questions into each network the computer is in. Without this only the network of the
// default route would be asked.
static void
SendQuestions(int socket, const std::vector<PrinterQuestion>& questions)
{
	std::vector<uint8> packet;
	PrinterAnswers::BuildQuery(questions, packet);

	sockaddr_in group;
	memset(&group, 0, sizeof(group));
	group.sin_family = AF_INET;
	group.sin_port = htons(kSearchPort);
	group.sin_addr.s_addr = inet_addr(kSearchGroup);

	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		if ((interface.Flags() & IFF_LOOPBACK) != 0 || (interface.Flags() & IFF_UP) == 0)
			continue;
		int32 index = interface.FindFirstAddress(AF_INET);
		BNetworkInterfaceAddress address;
		if (index < 0 || interface.GetAddressAt(index, address) != B_OK)
			continue;
		sockaddr_in local;
		memcpy(&local, &address.Address().SockAddr(), sizeof(local));
		if (local.sin_addr.s_addr == INADDR_ANY
			|| setsockopt(socket, IPPROTO_IP, IP_MULTICAST_IF, &local.sin_addr,
				sizeof(local.sin_addr)) != 0)
			continue;
		sendto(socket, &packet[0], packet.size(), 0, reinterpret_cast<sockaddr*>(&group),
			sizeof(group));
	}
}


static void
ReceiveAnswers(int socket, PrinterAnswers& answers)
{
	std::vector<uint8> packet(kPacketSize);
	bigtime_t end = system_time() + kSearchRoundTime;
	for (;;) {
		bigtime_t left = end - system_time();
		if (left <= 0)
			return;
		pollfd wanted;
		wanted.fd = socket;
		wanted.events = POLLIN;
		wanted.revents = 0;
		if (poll(&wanted, 1, static_cast<int>(left / 1000) + 1) <= 0)
			return;

		sockaddr_in sender;
		socklen_t senderSize = sizeof(sender);
		ssize_t size = recvfrom(socket, &packet[0], packet.size(), 0,
			reinterpret_cast<sockaddr*>(&sender), &senderSize);
		if (size < 0)
			return;
		// an answer comes from the port of the service, anything else is not one
		if (sender.sin_port == htons(kSearchPort))
			answers.AddPacket(&packet[0], static_cast<size_t>(size));
	}
}


// Asks the printers in the local network to tell about themselves, a few times because packets
// get lost. Takes three seconds.
static void
SearchNetwork(std::vector<PrinterEntry>& printers)
{
	printers.clear();
	int searchSocket = socket(AF_INET, SOCK_DGRAM, 0);
	if (searchSocket < 0)
		return;
	PrinterAnswers answers;
	for (int32 round = 0; round < kSearchRounds; round++) {
		std::vector<PrinterQuestion> questions;
		answers.GetQuestions(questions);
		SendQuestions(searchSocket, questions);
		ReceiveAnswers(searchSocket, answers);
	}
	close(searchSocket);
	answers.GetPrinters(printers);
}


static void
Search(const BMessenger& target)
{
	std::vector<PrinterEntry> printers;
	BMessage ports(kPrinterMsgPorts);
	BString name;
	if (GetDefaultPrinter(name) == B_OK) {
		ports.AddString("default", name);
		ListPrinterPorts(printers);
	}
	PackPrinters(printers, ports);
	target.SendMessage(&ports);

	SearchNetwork(printers);
	BMessage network(kPrinterMsgNetwork);
	PackPrinters(printers, network);
	target.SendMessage(&network);
}


static int32
PrinterJobThread(void* data)
{
	PrinterJob* job = static_cast<PrinterJob*>(data);
	status_t status = B_OK;
	BString name = job->printer.name;
	switch (job->kind) {
		case kPrinterSearch:
			Search(job->target);
			delete job;
			return 0;
		case kPrinterAdd:
			status = AddPrinter(job->printer, job->driver, name);
			break;
		case kPrinterSetDefault:
			status = SetDefaultPrinter(name);
			break;
		case kPrinterRemove:
			status = RemovePrinter(name);
			break;
	}
	if (status != B_OK) {
		Nocturne::Log::Error("printer job %d failed: %s", static_cast<int>(job->kind),
			strerror(status));
	}

	BMessage done(kPrinterMsgJobDone);
	done.AddInt32("job", job->kind);
	done.AddInt32("status", status);
	done.AddString("name", name);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}


status_t
StartPrinterJob(const PrinterJob& job)
{
	PrinterJob* copy = new PrinterJob(job);
	thread_id thread
		= spawn_thread(PrinterJobThread, "printer job", B_NORMAL_PRIORITY, copy);
	if (thread < 0) {
		delete copy;
		return thread;
	}
	return resume_thread(thread);
}


void
UnpackPrinters(const BMessage& message, std::vector<PrinterEntry>& printers)
{
	printers.clear();
	PrinterEntry printer;
	for (int32 i = 0; message.FindString("name", i, &printer.name) == B_OK; i++) {
		if (message.FindString("transport", i, &printer.transport) != B_OK
			|| message.FindString("address", i, &printer.address) != B_OK
			|| message.FindString("detail", i, &printer.detail) != B_OK
			|| message.FindString("formats", i, &printer.formats) != B_OK)
			return;
		printers.push_back(printer);
	}
}


void
PackPrinters(const std::vector<PrinterEntry>& printers, BMessage& message)
{
	for (size_t i = 0; i < printers.size(); i++) {
		message.AddString("name", printers[i].name);
		message.AddString("transport", printers[i].transport);
		message.AddString("address", printers[i].address);
		message.AddString("detail", printers[i].detail);
		message.AddString("formats", printers[i].formats);
	}
}
