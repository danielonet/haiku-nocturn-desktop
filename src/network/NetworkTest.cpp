/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks how Nocturne Network reads and edits Haiku's network settings files, with text instead
// of the real files: `make test`, then ./NetworkTest.


#include "NetworkConfig.h"
#include "NetworkServices.h"
#include "NetworkText.h"

#include "NocturneTest.h"


static std::vector<BString>
Lines(const char* text)
{
	std::vector<BString> lines;
	SplitLines(BString(text), lines);
	return lines;
}


static void
TestText()
{
	NOCTURNE_CHECK_STRING(TrimmedFirstLine("  first line  \nsecond").String(), "first line");
	NOCTURNE_CHECK_STRING(TrimmedFirstLine("only").String(), "only");
	NOCTURNE_CHECK_STRING(TrimmedFirstLine("").String(), "");

	std::vector<BString> lines = Lines("a\nb\n\nc");
	NOCTURNE_CHECK(lines.size() == 4);
	NOCTURNE_CHECK_STRING(lines[2].String(), "");
	NOCTURNE_CHECK_STRING(JoinLines(lines).String(), "a\nb\n\nc\n");
	NOCTURNE_CHECK(Lines("").empty());
	NOCTURNE_CHECK(Lines("one\n").size() == 1);

	NOCTURNE_CHECK_STRING(Trimmed("\t x y \n").String(), "x y");
	NOCTURNE_CHECK(CountChar("a{b{c}", '{') == 2);
	NOCTURNE_CHECK(CountChar("", '{') == 0);

	NOCTURNE_CHECK(IsIPv4("192.168.1.10"));
	NOCTURNE_CHECK(IsIPv4("0.0.0.0"));
	NOCTURNE_CHECK(!IsIPv4(""));
	NOCTURNE_CHECK(!IsIPv4("256.1.1.1"));
	NOCTURNE_CHECK(!IsIPv4("1.2.3"));
	NOCTURNE_CHECK(!IsIPv4("hello"));
	NOCTURNE_CHECK(!IsIPv4("::1"));
}


static void
TestMask()
{
	NOCTURNE_CHECK_STRING(MaskFromText("24").String(), "255.255.255.0");
	NOCTURNE_CHECK_STRING(MaskFromText("16").String(), "255.255.0.0");
	NOCTURNE_CHECK_STRING(MaskFromText("8").String(), "255.0.0.0");
	NOCTURNE_CHECK_STRING(MaskFromText("25").String(), "255.255.255.128");
	NOCTURNE_CHECK_STRING(MaskFromText("32").String(), "255.255.255.255");
	NOCTURNE_CHECK_STRING(MaskFromText("0").String(), "0.0.0.0");
	NOCTURNE_CHECK_STRING(MaskFromText("255.255.255.0").String(), "255.255.255.0");

	// text that is not a prefix length is not a mask
	NOCTURNE_CHECK_STRING(MaskFromText("").String(), "");
	NOCTURNE_CHECK_STRING(MaskFromText("33").String(), "");
	NOCTURNE_CHECK_STRING(MaskFromText("-1").String(), "");
	NOCTURNE_CHECK_STRING(MaskFromText("abc").String(), "");
	NOCTURNE_CHECK_STRING(MaskFromText("24abc").String(), "");
	NOCTURNE_CHECK_STRING(MaskFromText("/24").String(), "");
	NOCTURNE_CHECK_STRING(MaskFromText("2 4").String(), "");
}


static const char* const kInterfaces =
	"interface /dev/net/virtio/0 {\n"
	"\taddress {\n"
	"\t\tfamily inet\n"
	"\t\tauto_config true\n"
	"\t}\n"
	"\taddress {\n"
	"\t\tfamily inet6\n"
	"\t\tauto_config true\n"
	"\t}\n"
	"}\n"
	"\n"
	"interface \"wlan0\" {\n"
	"\tdisabled true\n"
	"\tmtu 1400\n"
	"\taddress {\n"
	"\t\tfamily inet\n"
	"\t\taddress 192.168.1.20\n"
	"\t\tmask 255.255.255.0\n"
	"\t\tgateway 192.168.1.1\n"
	"\t}\n"
	"}\n";


static void
TestFindInterfaceBlock()
{
	std::vector<BString> lines = Lines(kInterfaces);
	size_t first = 99;
	size_t last = 99;
	NOCTURNE_CHECK(FindInterfaceBlock(lines, "/dev/net/virtio/0", first, last));
	NOCTURNE_CHECK(first == 0);
	NOCTURNE_CHECK(last == 9);
	// the device name may be quoted
	NOCTURNE_CHECK(FindInterfaceBlock(lines, "wlan0", first, last));
	NOCTURNE_CHECK(first == 11);
	NOCTURNE_CHECK(last == 20);
	NOCTURNE_CHECK(!FindInterfaceBlock(lines, "wlan1", first, last));
	NOCTURNE_CHECK(!FindInterfaceBlock(lines, "wlan", first, last));

	// the opening brace on a line of its own
	lines = Lines("interface eth0\n{\n\taddress {\n\t\tfamily inet\n\t}\n}\nother\n");
	NOCTURNE_CHECK(FindInterfaceBlock(lines, "eth0", first, last));
	NOCTURNE_CHECK(first == 0);
	NOCTURNE_CHECK(last == 5);

	NOCTURNE_CHECK(!FindInterfaceBlock(Lines(""), "eth0", first, last));
}


static void
TestParseInterfaceConfig()
{
	std::vector<BString> lines = Lines(kInterfaces);

	InterfaceConfig wired = ParseInterfaceConfig(lines, "/dev/net/virtio/0");
	NOCTURNE_CHECK(wired.automatic);
	NOCTURNE_CHECK(!wired.disabled);
	NOCTURNE_CHECK(wired.mtu == 0);
	NOCTURNE_CHECK(wired.ipv6);

	InterfaceConfig wireless = ParseInterfaceConfig(lines, "wlan0");
	NOCTURNE_CHECK(!wireless.automatic);
	NOCTURNE_CHECK(wireless.disabled);
	NOCTURNE_CHECK(wireless.mtu == 1400);
	NOCTURNE_CHECK(!wireless.ipv6);
	NOCTURNE_CHECK_STRING(wireless.address.String(), "192.168.1.20");
	NOCTURNE_CHECK_STRING(wireless.mask.String(), "255.255.255.0");
	NOCTURNE_CHECK_STRING(wireless.gateway.String(), "192.168.1.1");

	// an interface that is not in the file has the defaults
	InterfaceConfig none = ParseInterfaceConfig(lines, "eth9");
	NOCTURNE_CHECK(none.automatic);
	NOCTURNE_CHECK(!none.disabled);
	NOCTURNE_CHECK(none.ipv6);

	// "disabled false" does not switch it off
	InterfaceConfig enabled = ParseInterfaceConfig(
		Lines("interface a {\n\tdisabled false\n\taddress {\n\t\tfamily inet\n"
			"\t\tauto_config false\n\t}\n}\n"), "a");
	NOCTURNE_CHECK(!enabled.disabled);
	NOCTURNE_CHECK(!enabled.automatic);
}


static void
TestInterfaceBlockText()
{
	InterfaceConfig automatic;
	NOCTURNE_CHECK_STRING(InterfaceBlockText("eth0", automatic).String(),
		"interface eth0 {\n\taddress {\n\t\tfamily inet\n\t\tauto_config true\n\t}\n"
		"\taddress {\n\t\tfamily inet6\n\t\tauto_config true\n\t}\n}\n");

	InterfaceConfig fixed;
	fixed.automatic = false;
	fixed.address = "10.0.0.5";
	fixed.mask = "255.0.0.0";
	fixed.gateway = "10.0.0.1";
	fixed.disabled = true;
	fixed.mtu = 1500;
	fixed.ipv6 = false;
	BString text = InterfaceBlockText("eth0", fixed);
	NOCTURNE_CHECK_STRING(text.String(),
		"interface eth0 {\n\tdisabled true\n\tmtu 1500\n\taddress {\n\t\tfamily inet\n"
		"\t\taddress 10.0.0.5\n\t\tmask 255.0.0.0\n\t\tgateway 10.0.0.1\n\t}\n}\n");

	// what is written reads back the same
	InterfaceConfig back = ParseInterfaceConfig(Lines(text.String()), "eth0");
	NOCTURNE_CHECK(!back.automatic);
	NOCTURNE_CHECK(back.disabled);
	NOCTURNE_CHECK(back.mtu == 1500);
	NOCTURNE_CHECK(!back.ipv6);
	NOCTURNE_CHECK_STRING(back.address.String(), "10.0.0.5");
	NOCTURNE_CHECK_STRING(back.mask.String(), "255.0.0.0");
	NOCTURNE_CHECK_STRING(back.gateway.String(), "10.0.0.1");

	// no gateway line when there is none
	fixed.gateway = "";
	NOCTURNE_CHECK(InterfaceBlockText("eth0", fixed).FindFirst("gateway") < 0);
}


static void
TestReplaceInterfaceBlock()
{
	InterfaceConfig fixed;
	fixed.automatic = false;
	fixed.address = "10.0.0.5";
	fixed.mask = "255.0.0.0";
	fixed.ipv6 = false;

	// the block of the device is replaced and the others stay
	BString changed = ReplaceInterfaceBlock(kInterfaces, "wlan0", fixed);
	std::vector<BString> lines = Lines(changed.String());
	InterfaceConfig wired = ParseInterfaceConfig(lines, "/dev/net/virtio/0");
	NOCTURNE_CHECK(wired.automatic);
	InterfaceConfig wireless = ParseInterfaceConfig(lines, "wlan0");
	NOCTURNE_CHECK_STRING(wireless.address.String(), "10.0.0.5");
	NOCTURNE_CHECK(!wireless.disabled);
	NOCTURNE_CHECK(changed.FindFirst("192.168.1.20") < 0);

	// a device that has no block gets one at the end, after an empty line
	BString added = ReplaceInterfaceBlock("interface a {\n}", "b", fixed);
	NOCTURNE_CHECK_STRING(added.String(),
		"interface a {\n}\n\ninterface b {\n\taddress {\n\t\tfamily inet\n\t\taddress 10.0.0.5\n"
		"\t\tmask 255.0.0.0\n\t}\n}\n");

	// an empty file just gets the block
	BString first = ReplaceInterfaceBlock("", "b", fixed);
	NOCTURNE_CHECK(first.StartsWith("interface b {\n"));
}


static const char* const kServices =
	"service ftp {\n"
	"\tlaunch ftpd\n"
	"}\n"
	"#service telnet {\n"
	"#\tlaunch telnetd\n"
	"#}\n"
	"service ssh {\n"
	"\tlaunch /bin/sshd -D\n"
	"\tdisabled true\n"
	"}\n"
	"service web {\n"
	"\tlaunch httpd\n"
	"\tdisabled false\n"
	"}\n";


static void
TestParseServices()
{
	std::vector<ServiceInfo> services;
	ParseServices(Lines(kServices), services);
	NOCTURNE_CHECK(services.size() == 4);

	NOCTURNE_CHECK_STRING(services[0].name.String(), "ftp");
	NOCTURNE_CHECK_STRING(services[0].command.String(), "ftpd");
	NOCTURNE_CHECK(services[0].enabled);
	NOCTURNE_CHECK(!services[0].commented);
	NOCTURNE_CHECK(services[0].first == 0);
	NOCTURNE_CHECK(services[0].last == 2);

	// a block that is commented out is off
	NOCTURNE_CHECK_STRING(services[1].name.String(), "telnet");
	NOCTURNE_CHECK(!services[1].enabled);
	NOCTURNE_CHECK(services[1].commented);
	NOCTURNE_CHECK_STRING(services[1].command.String(), "telnetd");

	NOCTURNE_CHECK_STRING(services[2].name.String(), "ssh");
	NOCTURNE_CHECK_STRING(services[2].command.String(), "/bin/sshd -D");
	NOCTURNE_CHECK(!services[2].enabled);
	NOCTURNE_CHECK(!services[2].commented);

	NOCTURNE_CHECK(services[3].enabled);

	std::vector<ServiceInfo> none;
	ParseServices(Lines(""), none);
	NOCTURNE_CHECK(none.empty());
}


static void
TestSwitchService()
{
	// off: a line "disabled true" goes in
	std::vector<BString> lines = Lines(kServices);
	NOCTURNE_CHECK(SwitchService(lines, "ftp", false) == B_OK);
	std::vector<ServiceInfo> services;
	ParseServices(lines, services);
	NOCTURNE_CHECK(!services[0].enabled);
	NOCTURNE_CHECK(lines.size() == Lines(kServices).size() + 1);
	NOCTURNE_CHECK_STRING(lines[2].String(), "\tdisabled true");

	// off again changes nothing
	size_t count = lines.size();
	NOCTURNE_CHECK(SwitchService(lines, "ftp", false) == B_OK);
	NOCTURNE_CHECK(lines.size() == count);

	// on: the line goes again
	NOCTURNE_CHECK(SwitchService(lines, "ftp", true) == B_OK);
	NOCTURNE_CHECK(lines.size() == Lines(kServices).size());
	services.clear();
	ParseServices(lines, services);
	NOCTURNE_CHECK(services[0].enabled);

	// a block that is commented out gets its # signs taken off
	NOCTURNE_CHECK(SwitchService(lines, "telnet", true) == B_OK);
	NOCTURNE_CHECK_STRING(lines[3].String(), "service telnet {");
	NOCTURNE_CHECK_STRING(lines[4].String(), "\tlaunch telnetd");
	services.clear();
	ParseServices(lines, services);
	NOCTURNE_CHECK(services[1].enabled);
	NOCTURNE_CHECK(!services[1].commented);

	// switching off one that is commented out leaves it alone
	lines = Lines(kServices);
	NOCTURNE_CHECK(SwitchService(lines, "telnet", false) == B_OK);
	NOCTURNE_CHECK(lines.size() == Lines(kServices).size());

	// a "disabled false" line stays when switching on
	lines = Lines(kServices);
	NOCTURNE_CHECK(SwitchService(lines, "web", true) == B_OK);
	NOCTURNE_CHECK(lines.size() == Lines(kServices).size());

	NOCTURNE_CHECK(SwitchService(lines, "nosuch", true) == B_NAME_NOT_FOUND);
}


int
main()
{
	TestText();
	TestMask();
	TestFindInterfaceBlock();
	TestParseInterfaceConfig();
	TestInterfaceBlockText();
	TestReplaceInterfaceBlock();
	TestParseServices();
	TestSwitchService();
	return NocturneTestResult();
}
