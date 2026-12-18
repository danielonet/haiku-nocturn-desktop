ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneLauncher
NocturneLauncher: Launcher.cpp $(ROOT)/src/common/GlassPanel.h $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneApps.cpp $(ROOT)/src/common/NocturneSystemIcons.cpp NocturneLauncher.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -ltracker
	rc -o NocturneLauncher.rsrc NocturneLauncher.rdef && xres -o $@ NocturneLauncher.rsrc && mimeset -f $@
clean:
	rm -f NocturneLauncher NocturneLauncher.rsrc
