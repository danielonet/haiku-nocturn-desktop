ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneLauncher
NocturneLauncher: Launcher.cpp $(ROOT)/src/common/NocturneSettings.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -ltracker
	rc -o NocturneLauncher.rsrc NocturneLauncher.rdef && xres -o $@ NocturneLauncher.rsrc && mimeset -f $@
clean:
	rm -f NocturneLauncher NocturneLauncher.rsrc
