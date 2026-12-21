/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Calculator: a compact scientific calculator after idea 1 of the calculator concepts
// (design/screens/calculator-options.html). A display like an LCD shows the expression, the
// answer and the state (2nd, degrees or radians, hyp, memory). Below are the keys, in a tactile
// raised style. The display takes the keyboard too: whole expressions such as "sqrt(x) * 2^10"
// or "12% of 80" can be typed. The answer shows while typing, Enter keeps it as "ans". The math
// is in Expression.cpp.


#include "CalculatorApp.h"

#include "NocturneLog.h"


int
main()
{
	Nocturne::Log::Start("NocturneCalculator");
	try {
		CalculatorApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
