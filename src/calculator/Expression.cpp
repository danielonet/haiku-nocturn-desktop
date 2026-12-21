/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "Expression.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>


namespace Nocturne {

namespace {

static const double kPi = 3.14159265358979323846;


// A number on its way through the parser. "percent" is set while the number is still a plain
// "10%", so that "200 + 10%" can mean ten percent of 200.
struct Value {
	double	number;
	bool	percent;
};


class Failure {
public:
	Failure(const std::string& message)
		:
		fMessage(message)
	{
	}

	const std::string& Message() const
	{
		return fMessage;
	}

private:
	std::string	fMessage;
};


class Parser {
public:
	Parser(const char* text, bool degrees, double answer,
		const std::map<std::string, double>& variables)
		:
		fText(text),
		fPosition(0),
		fDegrees(degrees),
		fAnswer(answer),
		fVariables(variables)
	{
	}

	// "name = expression" or just an expression. "name" is empty when there is none.
	double
	Statement(std::string* name)
	{
		_SkipSpace();
		size_t start = fPosition;
		std::string word = _Word();
		fPosition += word.length();
		_SkipSpace();
		if (word.length() > 0 && fPosition < fText.length() && fText[fPosition] == '='
			&& !_IsFunction(word) && !_IsConstant(word)) {
			fPosition++;
			*name = word;
		} else {
			fPosition = start;
			name->clear();
		}
		double result = _Sum().number;
		_SkipSpace();
		if (fPosition < fText.length()) {
			if (fText[fPosition] == ')')
				throw Failure("There is a ) with no ( before it");
			throw Failure(std::string("Cannot read \"") + fText.substr(fPosition, 6) + "\"");
		}
		return result;
	}

private:
	void
	_SkipSpace()
	{
		while (fPosition < fText.length() && isspace(static_cast<unsigned char>(fText[fPosition])))
			fPosition++;
	}

	bool
	_Match(const char* symbol)
	{
		_SkipSpace();
		size_t length = strlen(symbol);
		if (fText.compare(fPosition, length, symbol) == 0) {
			fPosition += length;
			return true;
		}
		return false;
	}

	// The next operator, if any, as one of "+", "-", "*", "/", with the typographic signs mapped
	char
	_PeekOperator(size_t* length)
	{
		_SkipSpace();
		if (fPosition >= fText.length())
			return '\0';
		char c = fText[fPosition];
		*length = 1;
		if (c == '+' || c == '-' || c == '/')
			return c;
		if (c == '*') {
			if (fPosition + 1 < fText.length() && fText[fPosition + 1] == '*')
				return '^';
			return c;
		}
		// × U+00D7, ÷ U+00F7, − U+2212, · U+00B7
		if (fText.compare(fPosition, 2, "\xC3\x97") == 0
			|| fText.compare(fPosition, 2, "\xC2\xB7") == 0) {
			*length = 2;
			return '*';
		}
		if (fText.compare(fPosition, 2, "\xC3\xB7") == 0) {
			*length = 2;
			return '/';
		}
		if (fText.compare(fPosition, 3, "\xE2\x88\x92") == 0) {
			*length = 3;
			return '-';
		}
		return '\0';
	}

	std::string
	_Word()
	{
		size_t end = fPosition;
		while (end < fText.length()
			&& (isalpha(static_cast<unsigned char>(fText[end])) || fText[end] == '_'
				|| (end > fPosition && isdigit(static_cast<unsigned char>(fText[end])))))
			end++;
		std::string word = fText.substr(fPosition, end - fPosition);
		for (size_t i = 0; i < word.length(); i++)
			word[i] = static_cast<char>(tolower(static_cast<unsigned char>(word[i])));
		return word;
	}

	static bool
	_IsConstant(const std::string& word)
	{
		return word == "pi" || word == "e" || word == "tau" || word == "phi" || word == "ans";
	}

	static bool
	_IsFunction(const std::string& word)
	{
		static const char* const kNames[] = {"sin", "cos", "tan", "asin", "acos", "atan", "sinh",
			"cosh", "tanh", "asinh", "acosh", "atanh", "ln", "log", "log2", "exp", "sqrt", "cbrt",
			"abs", "floor", "ceil", "round", "sign", "fact", "pow", "mod", "atan2", "min", "max",
			"hypot", "root", NULL};
		for (int32 i = 0; kNames[i] != NULL; i++) {
			if (word == kNames[i])
				return true;
		}
		return false;
	}

	Value
	_Sum()
	{
		Value left = _Product();
		for (;;) {
			size_t length;
			char op = _PeekOperator(&length);
			if (op != '+' && op != '-')
				return left;
			fPosition += length;
			Value right = _Product();
			double number = right.number;
			if (right.percent)
				number = left.number * right.number;
			left.number = op == '+' ? left.number + number : left.number - number;
			left.percent = false;
		}
	}

	Value
	_Product()
	{
		Value left = _Unary();
		for (;;) {
			size_t length;
			char op = _PeekOperator(&length);
			if (op == '*' || op == '/') {
				fPosition += length;
				Value right = _Unary();
				if (op == '*')
					left.number *= right.number;
				else {
					if (right.number == 0)
						throw Failure("Cannot divide by zero");
					left.number /= right.number;
				}
				left.percent = false;
				continue;
			}
			if (_Word() == "of" && fPosition < fText.length()) {
				size_t before = fPosition;
				fPosition += 2;
				_SkipSpace();
				if (_StartsPrimary()) {
					Value right = _Unary();
					left.number *= right.number;
					left.percent = false;
					continue;
				}
				fPosition = before;
			}
			if (_Word() == "mod") {
				fPosition += 3;
				Value right = _Unary();
				if (right.number == 0)
					throw Failure("Cannot divide by zero");
				left.number = fmod(left.number, right.number);
				left.percent = false;
				continue;
			}
			// two things side by side multiply: 2pi, 3(4+1), 2 sqrt(9)
			if (_StartsPrimary()) {
				Value right = _Unary();
				left.number *= right.number;
				left.percent = false;
				continue;
			}
			return left;
		}
	}

	// Whether a number, a name, a bracket or a root sign comes next
	bool
	_StartsPrimary()
	{
		_SkipSpace();
		if (fPosition >= fText.length())
			return false;
		unsigned char c = static_cast<unsigned char>(fText[fPosition]);
		if (isdigit(c) || c == '.' || c == '(')
			return true;
		// √ U+221A, π U+03C0
		if (fText.compare(fPosition, 3, "\xE2\x88\x9A") == 0
			|| fText.compare(fPosition, 2, "\xCF\x80") == 0)
			return true;
		if (isalpha(c)) {
			std::string word = _Word();
			return word != "of" && word != "mod";
		}
		return false;
	}

	Value
	_Unary()
	{
		size_t length;
		char op = _PeekOperator(&length);
		if (op == '-' || op == '+') {
			fPosition += length;
			Value value = _Unary();
			if (op == '-')
				value.number = -value.number;
			return value;
		}
		return _Power();
	}

	Value
	_Power()
	{
		Value base = _Postfix();
		size_t length;
		char op = _PeekOperator(&length);
		if (op == '^' || (_Match("^"))) {
			if (op == '^')
				fPosition += length + 1;
			Value exponent = _Unary();
			double number = pow(base.number, exponent.number);
			if (isnan(number))
				throw Failure("That power is not a real number");
			base.number = number;
			base.percent = false;
		}
		return base;
	}

	Value
	_Postfix()
	{
		Value value = _Primary();
		for (;;) {
			_SkipSpace();
			if (fPosition >= fText.length())
				return value;
			if (fText[fPosition] == '!' && !(fPosition + 1 < fText.length()
					&& fText[fPosition + 1] == '=')) {
				fPosition++;
				value.number = _Factorial(value.number);
				value.percent = false;
			} else if (fText[fPosition] == '%') {
				fPosition++;
				value.number /= 100;
				value.percent = true;
			} else if (fText.compare(fPosition, 2, "\xC2\xB2") == 0) {
				fPosition += 2;
				value.number *= value.number;
				value.percent = false;
			} else if (fText.compare(fPosition, 2, "\xC2\xB3") == 0) {
				fPosition += 2;
				value.number = value.number * value.number * value.number;
				value.percent = false;
			} else
				return value;
		}
	}

	static double
	_Factorial(double number)
	{
		if (number < 0 || number != floor(number))
			throw Failure("The factorial needs a whole number, 0 or more");
		if (number > 170)
			throw Failure("The factorial is too large");
		return round(tgamma(number + 1));
	}

	Value
	_Primary()
	{
		_SkipSpace();
		if (fPosition >= fText.length())
			throw Failure("The line ends too early");
		unsigned char c = static_cast<unsigned char>(fText[fPosition]);
		Value value = {0, false};

		if (c == '(') {
			fPosition++;
			value = _Sum();
			if (!_Match(")"))
				throw Failure("A ( is not closed");
			value.percent = false;
			return value;
		}
		if (isdigit(c) || c == '.') {
			value.number = _Number();
			return value;
		}
		if (fText.compare(fPosition, 3, "\xE2\x88\x9A") == 0) {
			fPosition += 3;
			double number = _Unary().number;
			if (number < 0)
				throw Failure("The square root of a negative number is not real");
			value.number = sqrt(number);
			return value;
		}
		if (fText.compare(fPosition, 2, "\xCF\x80") == 0) {
			fPosition += 2;
			value.number = kPi;
			return value;
		}
		if (isalpha(c)) {
			std::string word = _Word();
			fPosition += word.length();
			if (_IsFunction(word)) {
				value.number = _Call(word);
				return value;
			}
			value.number = _Name(word);
			return value;
		}
		throw Failure(std::string("Cannot read \"") + fText.substr(fPosition, 6) + "\"");
	}

	double
	_Number()
	{
		size_t start = fPosition;
		if (fText.compare(fPosition, 2, "0x") == 0 || fText.compare(fPosition, 2, "0X") == 0) {
			fPosition += 2;
			size_t digits = fPosition;
			while (fPosition < fText.length()
				&& isxdigit(static_cast<unsigned char>(fText[fPosition])))
				fPosition++;
			if (digits == fPosition)
				throw Failure("A hexadecimal number needs digits after 0x");
			return static_cast<double>(strtoull(fText.substr(digits).c_str(), NULL, 16));
		}
		if (fText.compare(fPosition, 2, "0b") == 0 || fText.compare(fPosition, 2, "0B") == 0) {
			fPosition += 2;
			size_t digits = fPosition;
			while (fPosition < fText.length()
				&& (fText[fPosition] == '0' || fText[fPosition] == '1'))
				fPosition++;
			if (digits == fPosition)
				throw Failure("A binary number needs digits after 0b");
			return static_cast<double>(strtoull(fText.substr(digits).c_str(), NULL, 2));
		}
		bool dot = false;
		while (fPosition < fText.length()) {
			char c = fText[fPosition];
			if (isdigit(static_cast<unsigned char>(c)))
				fPosition++;
			else if (c == '.' && !dot) {
				dot = true;
				fPosition++;
			} else
				break;
		}
		if (fPosition == start + 1 && fText[start] == '.')
			throw Failure("A lone . is not a number");
		// 1e3 and 2.5e-4, but 2e alone is 2 times e
		if (fPosition < fText.length() && (fText[fPosition] == 'e' || fText[fPosition] == 'E')) {
			size_t at = fPosition + 1;
			if (at < fText.length() && (fText[at] == '+' || fText[at] == '-'))
				at++;
			if (at < fText.length() && isdigit(static_cast<unsigned char>(fText[at]))) {
				while (at < fText.length() && isdigit(static_cast<unsigned char>(fText[at])))
					at++;
				fPosition = at;
			}
		}
		return strtod(fText.substr(start, fPosition - start).c_str(), NULL);
	}

	double
	_Name(const std::string& word)
	{
		if (word == "pi")
			return kPi;
		if (word == "tau")
			return 2 * kPi;
		if (word == "e")
			return exp(1.0);
		if (word == "phi")
			return (1 + sqrt(5.0)) / 2;
		if (word == "ans")
			return fAnswer;
		std::map<std::string, double>::const_iterator found = fVariables.find(word);
		if (found != fVariables.end())
			return found->second;
		throw Failure("\"" + word + "\" is not a known name");
	}

	double
	_Call(const std::string& name)
	{
		if (!_Match("("))
			throw Failure("\"" + name + "\" needs its number in brackets, like " + name + "(2)");
		std::vector<double> arguments;
		_SkipSpace();
		if (!_Match(")")) {
			for (;;) {
				arguments.push_back(_Sum().number);
				if (_Match(","))
					continue;
				if (_Match(")"))
					break;
				throw Failure("A ( is not closed");
			}
		}
		return _Apply(name, arguments);
	}

	double
	_ToRadians(double angle) const
	{
		return fDegrees ? angle * kPi / 180 : angle;
	}

	double
	_FromRadians(double angle) const
	{
		return fDegrees ? angle * 180 / kPi : angle;
	}

	// sin, cos or tan in degrees, exact at the multiples of 90
	double
	_Trigonometry(const std::string& name, double angle) const
	{
		if (!fDegrees) {
			double result = name == "sin" ? sin(angle) : name == "cos" ? cos(angle) : tan(angle);
			if (name == "tan" && fabs(cos(angle)) < 1e-15)
				throw Failure("The tangent is not defined there");
			return fabs(result) < 1e-15 ? 0 : result;
		}
		double turn = fmod(angle, 360);
		if (turn < 0)
			turn += 360;
		if (name == "sin") {
			if (turn == 0 || turn == 180)
				return 0;
			if (turn == 90)
				return 1;
			if (turn == 270)
				return -1;
			return sin(turn * kPi / 180);
		}
		if (name == "cos") {
			if (turn == 90 || turn == 270)
				return 0;
			if (turn == 0)
				return 1;
			if (turn == 180)
				return -1;
			return cos(turn * kPi / 180);
		}
		if (turn == 0 || turn == 180)
			return 0;
		if (turn == 90 || turn == 270)
			throw Failure("The tangent is not defined there");
		return tan(turn * kPi / 180);
	}

	double
	_Apply(const std::string& name, const std::vector<double>& a) const
	{
		size_t count = a.size();
		bool two = name == "pow" || name == "mod" || name == "atan2" || name == "min"
			|| name == "max" || name == "hypot" || name == "root";
		if (two && count != 2)
			throw Failure("\"" + name + "\" needs two numbers, separated by a comma");
		if (!two && count != 1)
			throw Failure("\"" + name + "\" needs one number");
		double x = a[0];

		if (name == "sin" || name == "cos" || name == "tan")
			return _Trigonometry(name, x);
		if (name == "asin" || name == "acos") {
			if (x < -1 || x > 1)
				throw Failure("The inverse " + name.substr(1) + " needs a number from -1 to 1");
			return _FromRadians(name == "asin" ? asin(x) : acos(x));
		}
		if (name == "atan")
			return _FromRadians(atan(x));
		if (name == "atan2")
			return _FromRadians(atan2(x, a[1]));
		if (name == "sinh")
			return sinh(x);
		if (name == "cosh")
			return cosh(x);
		if (name == "tanh")
			return tanh(x);
		if (name == "asinh")
			return asinh(x);
		if (name == "acosh") {
			if (x < 1)
				throw Failure("acosh needs 1 or more");
			return acosh(x);
		}
		if (name == "atanh") {
			if (x <= -1 || x >= 1)
				throw Failure("atanh needs a number between -1 and 1");
			return atanh(x);
		}
		if (name == "ln" || name == "log" || name == "log2") {
			if (x <= 0)
				throw Failure("A logarithm needs a number above 0");
			return name == "ln" ? log(x) : name == "log" ? log10(x) : log2(x);
		}
		if (name == "exp")
			return exp(x);
		if (name == "sqrt") {
			if (x < 0)
				throw Failure("The square root of a negative number is not real");
			return sqrt(x);
		}
		if (name == "cbrt")
			return cbrt(x);
		if (name == "root") {
			if (a[1] == 0)
				throw Failure("The 0th root does not exist");
			if (x < 0 && fmod(a[1], 2) == 0)
				throw Failure("An even root of a negative number is not real");
			return x < 0 ? -pow(-x, 1 / a[1]) : pow(x, 1 / a[1]);
		}
		if (name == "abs")
			return fabs(x);
		if (name == "floor")
			return floor(x);
		if (name == "ceil")
			return ceil(x);
		if (name == "round")
			return round(x);
		if (name == "sign")
			return x > 0 ? 1 : x < 0 ? -1 : 0;
		if (name == "fact")
			return _Factorial(x);
		if (name == "pow") {
			double result = pow(x, a[1]);
			if (isnan(result))
				throw Failure("That power is not a real number");
			return result;
		}
		if (name == "mod") {
			if (a[1] == 0)
				throw Failure("Cannot divide by zero");
			return fmod(x, a[1]);
		}
		if (name == "min")
			return x < a[1] ? x : a[1];
		if (name == "max")
			return x > a[1] ? x : a[1];
		if (name == "hypot")
			return hypot(x, a[1]);
		throw Failure("\"" + name + "\" is not a function I know");
	}

	std::string								fText;
	size_t									fPosition;
	bool									fDegrees;
	double									fAnswer;
	const std::map<std::string, double>&	fVariables;
};

}	// namespace


Calculation::Calculation()
	:
	fDegrees(true),
	fAnswer(0)
{
}


bool
Calculation::Evaluate(const char* text, double* result, std::string* error, bool keep)
{
	Parser parser(text, fDegrees, fAnswer, fVariables);
	try {
		std::string name;
		double number = parser.Statement(&name);
		if (isnan(number))
			throw Failure("That is not a number");
		if (isinf(number))
			throw Failure("The result is too large");
		*result = number;
		if (keep) {
			fAnswer = number;
			if (name.length() > 0)
				fVariables[name] = number;
		}
		return true;
	} catch (const Failure& failure) {
		*error = failure.Message();
		return false;
	}
}


void
Calculation::ClearVariables()
{
	fVariables.clear();
}


// Up to 12 digits, so that 0.1 + 0.2 reads 0.3, without trailing zeros
std::string
Calculation::Format(double value)
{
	if (value == 0)
		return "0";
	char buffer[64];
	snprintf(buffer, sizeof(buffer), "%.12g", value);
	std::string text = buffer;
	size_t exponent = text.find('e');
	if (exponent == std::string::npos)
		return text;
	// 1.5e+20 reads better as 1.5e20, and 1e-05 as 1e-5
	std::string mantissa = text.substr(0, exponent);
	std::string power = text.substr(exponent + 1);
	bool negative = power.length() > 0 && power[0] == '-';
	if (power.length() > 0 && (power[0] == '+' || power[0] == '-'))
		power.erase(0, 1);
	while (power.length() > 1 && power[0] == '0')
		power.erase(0, 1);
	return mantissa + "e" + (negative ? "-" : "") + power;
}

}	// namespace Nocturne
