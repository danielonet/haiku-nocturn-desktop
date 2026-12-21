/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_TEXT_H
#define NETWORK_TEXT_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


BString TrimmedFirstLine(const BString& text);
void SplitLines(const BString& text, std::vector<BString>& lines);
BString JoinLines(const std::vector<BString>& lines);
BString Trimmed(const BString& text);
int32 CountChar(const BString& text, char c);
// Whether the text is an IPv4 address in dotted form.
bool IsIPv4(const BString& text);
// "24" or "255.255.255.0": the mask in dotted form, or an empty string for anything else.
BString MaskFromText(const BString& text);


#endif	// NETWORK_TEXT_H
