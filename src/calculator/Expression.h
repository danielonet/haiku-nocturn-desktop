/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef EXPRESSION_H
#define EXPRESSION_H


#include <map>
#include <string>

#include <SupportDefs.h>


// The engine of Nocturne Calculator: it reads a line such as "sqrt(x) * 2^10", "12% of 80",
// "5! + ans" or "x = 4" and gives the number. It uses no Haiku classes, so it can be tested
// anywhere.

namespace Nocturne {

class Calculation {
public:
								Calculation();

			bool				Degrees() const
									{ return fDegrees; }
			void				SetDegrees(bool degrees)
									{ fDegrees = degrees; }

			double				Answer() const
									{ return fAnswer; }

			// Reads the line. On success the number is in "result". On failure "error" says what
			// is wrong, in words for the user. A line that is only being tried (while the user
			// types) leaves the answer and the variables alone. A kept line sets "ans", and
			// "x = 4" sets x.
			bool				Evaluate(const char* text, double* result, std::string* error,
									bool keep);

			const std::map<std::string, double>&
								Variables() const
									{ return fVariables; }
			void				ClearVariables();

	static	std::string			Format(double value);

private:
			bool				fDegrees;
			double				fAnswer;
			std::map<std::string, double> fVariables;
};

}	// namespace Nocturne


#endif	// EXPRESSION_H
