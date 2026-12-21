/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef STATS_VIEW_H
#define STATS_VIEW_H


#include <vector>

#include <String.h>
#include <View.h>

#include "History.h"


class StatsView : public BView {
public:
	StatsView(const char* name);
	void Clear();
	void Add(const char* label, const BString& value);
	virtual void Draw(BRect);

private:
	std::vector<BString> fLabels;
	std::vector<BString> fValues;
};


#endif	// STATS_VIEW_H
