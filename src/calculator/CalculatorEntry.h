/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CALCULATOR_ENTRY_H
#define CALCULATOR_ENTRY_H


#include <string>

#include "CalculatorKeys.h"
#include "Expression.h"


// What the user has typed into the calculator and what the keys do to it: the line, the memory,
// and the 2nd and hyp switches. It uses no Haiku classes, so the window only has to show it and
// it can be tested anywhere.
class CalculatorEntry {
public:
								CalculatorEntry();

	// Does what the key with this index in kKeys does. True when the labels of the keys have to
	// be drawn again (2nd, hyp, Mode, or AC).
			bool				Press(int32 index);

			void				Insert(const char* text);
			void				Backspace();
	// C, or AC when the line is already empty. True when the labels of the keys have to be drawn
	// again.
			bool				Clear();
			void				ClearLine();
			void				Negate();
	// Enter: a good answer replaces the line, ready for more, and becomes "ans". When the line is
	// wrong, "error" says why and it is shown from then on, until the line is changed.
			bool				Keep(std::string* error);
			void				Memory(KeyAction action);

	// The answer as the line stands, without keeping anything, and the mistake to show with it
			void				Preview(std::string* result, std::string* problem);
	// The value the memory keys work on: the line as it stands, or the last answer
			bool				CurrentValue(double* value);

			const std::string&	Line() const
									{ return fLine; }
			bool				Second() const
									{ return fSecond; }
			bool				Hyperbolic() const
									{ return fHyperbolic; }
			bool				Degrees() const
									{ return fCalculation.Degrees(); }
			void				SetDegrees(bool degrees)
									{ fCalculation.SetDegrees(degrees); }
			double				MemoryValue() const
									{ return fMemory; }

	// Pasted text as one line: line breaks and tabs are not part of an expression
	static	std::string			PasteLine(const char* text, int32 length);

private:
			Nocturne::Calculation fCalculation;
			std::string			fLine;
			double				fMemory;
			bool				fSecond;
			bool				fHyperbolic;
			bool				fFresh;
			bool				fShowProblems;
};


#endif	// CALCULATOR_ENTRY_H
