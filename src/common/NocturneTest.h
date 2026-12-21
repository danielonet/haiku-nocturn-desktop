/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_TEST_H
#define NOCTURNE_TEST_H


// A few lines to write a unit test in. A test program calls the CHECK macros and ends with
// "return NocturneTestResult();", which prints the totals and is 0 only when nothing failed.

#include <stdio.h>
#include <string.h>

#include <string>


static int gNocturneTestChecks = 0;
static int gNocturneTestFailures = 0;


static inline void
NocturneTestReport(bool passed, const char* file, int line, const char* what)
{
	gNocturneTestChecks++;
	if (!passed) {
		gNocturneTestFailures++;
		printf("FAIL %s:%d: %s\n", file, line, what);
	}
}


static inline int
NocturneTestResult()
{
	printf("%d checks, %d failures\n", gNocturneTestChecks, gNocturneTestFailures);
	return gNocturneTestFailures == 0 ? 0 : 1;
}


#define NOCTURNE_CHECK(condition) \
	NocturneTestReport((condition), __FILE__, __LINE__, #condition)


#define NOCTURNE_CHECK_STRING(actual, expected) \
	do { \
		std::string actualValue(actual); \
		std::string expectedValue(expected); \
		std::string what = std::string(#actual) + " is \"" + actualValue + "\", expected \"" \
			+ expectedValue + "\""; \
		NocturneTestReport(actualValue == expectedValue, __FILE__, __LINE__, what.c_str()); \
	} while (false)


#endif	// NOCTURNE_TEST_H
