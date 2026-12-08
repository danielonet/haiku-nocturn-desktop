ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneDock
NocturneDock: Dock.cpp $(ROOT)/src/common/NocturneSettings.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lbnetapi -lmedia -ltracker
	rc -o NocturneDock.rsrc NocturneDock.rdef && xres -o $@ NocturneDock.rsrc
clean:
	rm -f NocturneDock NocturneDock.rsrc
