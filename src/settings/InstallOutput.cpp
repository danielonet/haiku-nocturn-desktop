/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "InstallOutput.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>


bool
FeedInstallOutput(int character, int32& escape, BString& line)
{
	bool finished = character == EOF || character == '\n' || character == '\r';
	if (finished)
		return true;
	if (escape == 0 && character == 27)
		escape = 1;
	else if (escape == 1)
		escape = character == '[' ? 2 : 0;
	else if (escape == 2)
		escape = isalpha(character) ? 0 : 2;
	else
		line << static_cast<char>(character);
	return false;
}


bool
ProgressPercent(const BString& line, float* percent)
{
	int32 end = line.FindFirst('%');
	if (end <= 0)
		return false;
	int32 begin = end;
	while (begin > 0 && isdigit(line.ByteAt(begin - 1)))
		begin--;
	if (begin == end)
		return false;
	*percent = static_cast<float>(atof(line.String() + begin));
	return true;
}
