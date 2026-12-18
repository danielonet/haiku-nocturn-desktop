ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneDock
NocturneDock: Dock.cpp BluetoothPopover.h GlassMenu.h $(ROOT)/src/common/GlassPanel.h NetworkPopover.h VolumePopover.h $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneWeather.cpp $(ROOT)/src/common/NocturneUpdates.cpp $(ROOT)/src/common/NocturneSystemIcons.cpp NocturneDock.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -lbluetooth -lbnetapi -lmedia -lpackage -ltracker
	rc -o NocturneDock.rsrc NocturneDock.rdef && xres -o $@ NocturneDock.rsrc
	xres -o NocturneDockIcon.rsrc -x VICN NocturneDock.rsrc && resattr -o $@ NocturneDockIcon.rsrc
clean:
	rm -f NocturneDock NocturneDock.rsrc NocturneDockIcon.rsrc
