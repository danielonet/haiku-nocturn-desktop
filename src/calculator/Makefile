ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneCalculator
NocturneCalculator: Calculator.cpp Expression.cpp Calculator.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(ROOT)/src/common/NocturneSettings.cpp -lbe
	rc -o Calculator.rsrc Calculator.rdef && xres -o $@ Calculator.rsrc && mimeset -f $@
test: ExpressionTest
	./ExpressionTest
ExpressionTest: ExpressionTest.cpp Expression.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
clean:
	rm -f NocturneCalculator Calculator.rsrc ExpressionTest
