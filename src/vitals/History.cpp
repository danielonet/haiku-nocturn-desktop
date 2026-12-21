/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "History.h"

#include <algorithm>


History::History()
{
}


void
History::Add(float value)
{
	fValues.push_back(value);
	if (static_cast<int32>(fValues.size()) > kHistoryLength)
		fValues.erase(fValues.begin());
}


int32
History::Count() const
{
	return static_cast<int32>(fValues.size());
}


float
History::At(int32 index) const
{
	return fValues[index];
}


float
History::Last() const
{
	return fValues.empty() ? 0 : fValues.back();
}


float
History::Maximum() const
{
	float maximum = 0;
	for (size_t i = 0; i < fValues.size(); i++)
		maximum = std::max(maximum, fValues[i]);
	return maximum;
}
