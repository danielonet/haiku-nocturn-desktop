/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the calculator engine against known answers: `make test`, then ./ExpressionTest.


#include "Expression.h"

#include "NocturneTest.h"


using namespace Nocturne;


struct Case {
	const char*	line;
	// the answer as it is shown, or "ERR" for a line that has to be refused
	const char*	answer;
};


static std::string
Evaluate(Calculation& calculation, const char* line)
{
	double result;
	std::string error;
	if (!calculation.Evaluate(line, &result, &error, true))
		return "ERR";
	return Calculation::Format(result);
}


static void
Run(Calculation& calculation, const Case* cases, int count)
{
	for (int i = 0; i < count; i++) {
		std::string got = Evaluate(calculation, cases[i].line);
		std::string what = std::string("\"") + cases[i].line + "\" gives \"" + got
			+ "\", expected \"" + cases[i].answer + "\"";
		NocturneTestReport(got == cases[i].answer, __FILE__, __LINE__, what.c_str());
	}
}


#define RUN(calculation, cases) Run(calculation, cases, sizeof(cases) / sizeof(cases[0]))


static void
TestArithmetic()
{
	static const Case cases[] = {
		{"1+2*3", "7"}, {"(1+2)*3", "9"}, {"2^10", "1024"}, {"2**3", "8"}, {"-2^2", "-4"},
		{"2^-1", "0.5"}, {"2^3^2", "512"}, {"10/4", "2.5"}, {"1/0", "ERR"}, {"0.1+0.2", "0.3"},
		{"12 \xC3\x97 8", "96"}, {"96 \xC3\xB7 3", "32"}, {"5 \xE2\x88\x92 2", "3"},
		{"2 3", "6"}, {"1e400", "ERR"}, {"1e20", "1e20"}, {"1/3", "0.333333333333"},
		{"1e-5", "1e-5"}, {"- 5 + 2", "-3"}, {"2 * -3", "-6"}, {"100/4/5", "5"},
		{"2^0.5", "1.41421356237"}, {"3(4+1)", "15"}, {"2 sqrt(9)", "6"}, {"5\xC2\xB2", "25"},
		{"2\xC2\xB3", "8"}, {"27^(1/3)", "3"}, {"(-8)^(1/3)", "ERR"}, {"0^0", "1"},
		{"7 mod 3", "1"}, {"7 mod 0", "ERR"}, {"-7 mod 3", "-1"}
	};
	Calculation calculation;
	RUN(calculation, cases);
}


static void
TestPercentAndFactorial()
{
	static const Case cases[] = {
		{"12% of 80", "9.6"}, {"50%", "0.5"}, {"200+10%", "220"}, {"200-10%", "180"},
		{"200*10%", "20"}, {"5!", "120"}, {"0!", "1"}, {"(-1)!", "ERR"}, {"171!", "ERR"},
		{"3!!", "720"}, {"2.5!", "ERR"}, {"fact(4)", "24"}
	};
	Calculation calculation;
	RUN(calculation, cases);
}


static void
TestNumbersAndNames()
{
	static const Case cases[] = {
		{"2pi", "6.28318530718"}, {"2\xCF\x80", "6.28318530718"}, {"tau", "6.28318530718"},
		{"phi", "1.61803398875"}, {"e", "2.71828182846"}, {"2e", "5.43656365692"},
		{"1e3", "1000"}, {"2.5e-2", "0.025"}, {"1.5e3+1", "1501"}, {"0x1F", "31"},
		{"0b101", "5"}, {"0x", "ERR"}, {"0b", "ERR"}, {"0b2", "ERR"}, {".", "ERR"},
		{".5", "0.5"}, {"#", "ERR"}, {"foo", "ERR"}
	};
	Calculation calculation;
	RUN(calculation, cases);
}


static void
TestVariablesAndAnswer()
{
	Calculation calculation;
	NOCTURNE_CHECK_STRING(Evaluate(calculation, "x = 4"), "4");
	NOCTURNE_CHECK_STRING(Evaluate(calculation, "x*2"), "8");
	NOCTURNE_CHECK_STRING(Evaluate(calculation, "sqrt(x)*2^10"), "2048");
	NOCTURNE_CHECK_STRING(Evaluate(calculation, "ans"), "2048");
	NOCTURNE_CHECK_STRING(Evaluate(calculation, "y"), "ERR");
	NOCTURNE_CHECK(calculation.Answer() == 2048);

	// a line that is only tried leaves the answer and the names alone
	double result;
	std::string error;
	NOCTURNE_CHECK(calculation.Evaluate("z = 9", &result, &error, false));
	NOCTURNE_CHECK(result == 9);
	NOCTURNE_CHECK_STRING(Evaluate(calculation, "z"), "ERR");
	NOCTURNE_CHECK(calculation.Answer() == 2048);

	calculation.ClearVariables();
	NOCTURNE_CHECK_STRING(Evaluate(calculation, "x"), "ERR");
}


static void
TestFunctions()
{
	static const Case cases[] = {
		{"sqrt(144)", "12"}, {"\xE2\x88\x9A" "144", "12"}, {"\xE2\x88\x9A(16)+1", "5"},
		{"sqrt(-1)", "ERR"}, {"ln(e)", "1"}, {"log(1000)", "3"}, {"log2(8)", "3"},
		{"log(0)", "ERR"}, {"ln(-1)", "ERR"}, {"exp(0)", "1"}, {"cbrt(27)", "3"},
		{"cbrt(-8)", "-2"}, {"root(27,3)", "3"}, {"root(8,0)", "ERR"}, {"root(-8,2)", "ERR"},
		{"root(-8,3)", "-2"}, {"abs(-3)", "3"}, {"floor(2.7)", "2"}, {"ceil(2.1)", "3"},
		{"round(2.5)", "3"}, {"sign(-4)", "-1"}, {"sign(0)", "0"}, {"sign(9)", "1"},
		{"pow(2,8)", "256"}, {"pow(-8,1/3)", "ERR"}, {"mod(7,3)", "1"}, {"mod(7,0)", "ERR"},
		{"min(3,9)", "3"}, {"min(9,3)", "3"}, {"max(3,9)", "9"}, {"max(9,3)", "9"},
		{"hypot(3,4)", "5"}, {"sinh(0)", "0"}, {"cosh(0)", "1"}, {"tanh(0)", "0"},
		{"asinh(0)", "0"}, {"acosh(1)", "0"}, {"acosh(0.5)", "ERR"}, {"atanh(0)", "0"},
		{"atanh(1)", "ERR"}, {"atanh(-1)", "ERR"}
	};
	Calculation calculation;
	RUN(calculation, cases);
}


static void
TestWrongLines()
{
	static const Case cases[] = {
		{"(1+2", "ERR"}, {"1+2)", "ERR"}, {"1+", "ERR"}, {"", "ERR"}, {"sin", "ERR"},
		{"foo(2)", "ERR"}, {"sin(1,2)", "ERR"}, {"pow(2)", "ERR"}, {"pow(1,2,3)", "ERR"},
		{"sqrt()", "ERR"}, {"sqrt(4", "ERR"}, {"sin(30", "ERR"}, {"sin 30", "ERR"}
	};
	Calculation calculation;
	RUN(calculation, cases);
}


static void
TestDegrees()
{
	static const Case cases[] = {
		{"sin(30)", "0.5"}, {"cos(60)", "0.5"}, {"sin(180)", "0"}, {"tan(45)", "1"},
		{"tan(90)", "ERR"}, {"tan(270)", "ERR"}, {"tan(180)", "0"}, {"sin(30)*2+log(1000)", "4"},
		{"asin(0.5)", "30"}, {"atan(1)", "45"}, {"acos(0.5)", "60"}, {"asin(2)", "ERR"},
		{"acos(-2)", "ERR"}, {"atan2(1,1)", "45"}, {"sin(-90)", "-1"}, {"sin(270)", "-1"},
		{"sin(90)", "1"}, {"sin(0)", "0"}, {"cos(0)", "1"}, {"cos(90)", "0"}, {"cos(180)", "-1"},
		{"cos(270)", "0"}, {"sin(-30)", "-0.5"}, {"sin(390)", "0.5"}
	};
	Calculation calculation;
	NOCTURNE_CHECK(calculation.Degrees());
	RUN(calculation, cases);
}


static void
TestRadians()
{
	static const Case cases[] = {
		{"sin(pi)", "0"}, {"cos(pi)", "-1"}, {"sin(pi/6)", "0.5"}, {"atan(1)*4", "3.14159265359"},
		{"tan(pi/2)", "ERR"}, {"sin(0)", "0"}, {"cos(pi/2)", "0"}, {"tan(pi/4)", "1"}
	};
	Calculation calculation;
	calculation.SetDegrees(false);
	NOCTURNE_CHECK(!calculation.Degrees());
	RUN(calculation, cases);
}


static void
TestFormat()
{
	NOCTURNE_CHECK_STRING(Calculation::Format(0), "0");
	NOCTURNE_CHECK_STRING(Calculation::Format(-0.0), "0");
	NOCTURNE_CHECK_STRING(Calculation::Format(1234567), "1234567");
	NOCTURNE_CHECK_STRING(Calculation::Format(-2.5), "-2.5");
	NOCTURNE_CHECK_STRING(Calculation::Format(1e-9), "1e-9");
}


int
main()
{
	TestArithmetic();
	TestPercentAndFactorial();
	TestNumbersAndNames();
	TestVariablesAndAnswer();
	TestFunctions();
	TestWrongLines();
	TestDegrees();
	TestRadians();
	TestFormat();
	return NocturneTestResult();
}
