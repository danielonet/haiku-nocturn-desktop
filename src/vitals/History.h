/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef HISTORY_H
#define HISTORY_H


#include <vector>

#include "VitalsDefs.h"


class History {
public:
	History();
	void Add(float value);
	int32 Count() const;
	float At(int32 index) const;
	float Last() const;
	float Maximum() const;

private:
	std::vector<float> fValues;
};


#endif	// HISTORY_H
