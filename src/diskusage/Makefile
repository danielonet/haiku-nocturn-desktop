ROOT ?= ../..
include $(ROOT)/src/Makefile.common

all: NocturneDiskUsage

SOURCES = DiskUsage.cpp DiskUsageApp.cpp DiskUsageWindow.cpp IconView.cpp InfoView.cpp \
	Scanner.cpp Views.cpp

NocturneDiskUsage: $(SOURCES) DiskUsage.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(ROOT)/src/common/NocturneSettings.cpp -lbe
	rc -o DiskUsage.rsrc DiskUsage.rdef && xres -o $@ DiskUsage.rsrc && mimeset -f $@

test: ScannerTest DiskUsageWindowsTest
	./ScannerTest
	./DiskUsageWindowsTest

ScannerTest: ScannerTest.cpp Scanner.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(ROOT)/src/common/NocturneSettings.cpp -lbe

DiskUsageWindowsTest: DiskUsageWindowsTest.cpp $(filter-out DiskUsage.cpp,$(SOURCES))
	$(CXX) $(CXXFLAGS) -o $@ $^ $(ROOT)/src/common/NocturneSettings.cpp -lbe

clean:
	rm -f NocturneDiskUsage DiskUsage.rsrc ScannerTest DiskUsageWindowsTest
