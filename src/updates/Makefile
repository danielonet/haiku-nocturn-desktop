ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneUpdates
NocturneUpdates: Updates.cpp $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneUpdates.cpp Updates.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -lpackage -ltracker
	rc -o Updates.rsrc Updates.rdef && xres -o $@ Updates.rsrc && mimeset -f $@
clean:
	rm -f NocturneUpdates Updates.rsrc
