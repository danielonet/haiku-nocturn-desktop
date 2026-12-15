/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the calculator engine against known answers: `make test`, then ./ExpressionTest.

#include "Expression.h"
#include <stdio.h>
#include <string.h>
using namespace Nocturne;
int fails = 0;
void T(Calculation& c, const char* in, const char* want) {
	double r; std::string e;
	std::string got = c.Evaluate(in, &r, &e, true) ? Calculation::Format(r) : "ERR: " + e;
	bool ok = got == want || (strcmp(want, "ERR") == 0 && got.rfind("ERR", 0) == 0);
	if (!ok) { fails++; printf("FAIL %-28s got %-30s want %s\n", in, got.c_str(), want); }
}
int main() {
	Calculation c;
	T(c,"1+2*3","7"); T(c,"(1+2)*3","9"); T(c,"2^10","1024"); T(c,"2**3","8"); T(c,"-2^2","-4"); T(c,"2^-1","0.5");
	T(c,"2^3^2","512"); T(c,"10/4","2.5"); T(c,"1/0","ERR"); T(c,"0.1+0.2","0.3");
	T(c,"12 × 8","96"); T(c,"96 ÷ 3","32"); T(c,"5 − 2","3");
	T(c,"sqrt(144)","12"); T(c,"√144","12"); T(c,"√(16)+1","5"); T(c,"sqrt(-1)","ERR");
	T(c,"sin(30)","0.5"); T(c,"cos(60)","0.5"); T(c,"sin(180)","0"); T(c,"tan(45)","1"); T(c,"tan(90)","ERR");
	T(c,"asin(0.5)","30"); T(c,"atan(1)","45"); T(c,"sin(30)*2+log(1000)","4");
	T(c,"5!","120"); T(c,"0!","1"); T(c,"(-1)!","ERR"); T(c,"171!","ERR"); T(c,"3!!","720");
	T(c,"12% of 80","9.6"); T(c,"50%","0.5"); T(c,"200+10%","220"); T(c,"200-10%","180"); T(c,"200*10%","20");
	T(c,"x = 4","4"); T(c,"x*2","8"); T(c,"sqrt(x)*2^10","2048"); T(c,"ans","2048");T(c,"y","ERR");
	T(c,"2pi","6.28318530718"); T(c,"2π","6.28318530718"); T(c,"3(4+1)","15"); T(c,"2 sqrt(9)","6");
	T(c,"e","2.71828182846"); T(c,"2e","5.43656365692"); T(c,"1e3","1000"); T(c,"2.5e-2","0.025"); T(c,"1.5e3+1","1501");
	T(c,"0x1F","31"); T(c,"0b101","5"); T(c,"7 mod 3","1"); T(c,"mod(7,3)","1"); T(c,"pow(2,8)","256"); T(c,"max(3,9)","9");
	T(c,"ln(e)","1"); T(c,"log(1000)","3"); T(c,"log2(8)","3"); T(c,"root(27,3)","3"); T(c,"abs(-3)","3"); T(c,"5²","25");
	T(c,"(1+2","ERR"); T(c,"1+2)","ERR"); T(c,"1+","ERR"); T(c,"","ERR"); T(c,"sin","ERR"); T(c,"foo(2)","ERR");
	T(c,"2 3","6"); T(c,"1e400","ERR"); T(c,"1e20","1e20"); T(c,"1/3","0.333333333333"); T(c,"1e-5","1e-5");
	T(c,"- 5 + 2","-3"); T(c,"2 * -3","-6"); T(c,"100/4/5","5"); T(c,"2^0.5","1.41421356237");
	c.SetDegrees(false);
	T(c,"sin(pi)","0"); T(c,"cos(pi)","-1"); T(c,"sin(pi/6)","0.5"); T(c,"atan(1)*4","3.14159265359"); T(c,"tan(pi/2)","ERR");
	printf("%d failures\n", fails);
	return fails;
}
