ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneCalculator
SOURCES = Calculator.cpp CalculatorApp.cpp CalculatorColors.cpp CalculatorEntry.cpp \
	CalculatorKeys.cpp CalculatorWindow.cpp DisplayView.cpp Expression.cpp KeyView.cpp \
	$(ROOT)/src/common/NocturneDrawing.cpp

NocturneCalculator: $(SOURCES) Calculator.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(ROOT)/src/common/NocturneSettings.cpp -lbe
	rc -o Calculator.rsrc Calculator.rdef && xres -o $@ Calculator.rsrc && mimeset -f $@
test: ExpressionTest CalculatorEntryTest CalculatorWindowTest
	./ExpressionTest
	./CalculatorEntryTest
	./CalculatorWindowTest

ExpressionTest: ExpressionTest.cpp Expression.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe

CalculatorEntryTest: CalculatorEntryTest.cpp CalculatorEntry.cpp CalculatorKeys.cpp Expression.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe

CalculatorWindowTest: CalculatorWindowTest.cpp $(filter-out Calculator.cpp,$(SOURCES))
	$(CXX) $(CXXFLAGS) -o $@ $^ $(ROOT)/src/common/NocturneSettings.cpp -lbe

clean:
	rm -f NocturneCalculator Calculator.rsrc ExpressionTest CalculatorEntryTest CalculatorWindowTest
