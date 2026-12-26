ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneWatchdog
SOURCES = Watchdog.cpp WatchdogApp.cpp WatchPolicy.cpp
LIBS = -lbe

NocturneWatchdog: $(SOURCES) $(ROOT)/src/common/NocturneSettings.cpp Watchdog.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(LIBS)
	rc -o Watchdog.rsrc Watchdog.rdef && xres -o $@ Watchdog.rsrc && mimeset -f $@

test: WatchdogTest
	./WatchdogTest

WatchdogTest: WatchdogTest.cpp WatchPolicy.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f NocturneWatchdog Watchdog.rsrc WatchdogTest
