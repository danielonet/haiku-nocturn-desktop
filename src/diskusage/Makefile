ROOT ?= ../..
include $(ROOT)/src/Makefile.common

all: NocturneDiskUsage

NocturneDiskUsage: DiskUsage.cpp Scanner.cpp Views.cpp InfoView.cpp DiskUsage.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(ROOT)/src/common/NocturneSettings.cpp -lbe
	rc -o DiskUsage.rsrc DiskUsage.rdef && xres -o $@ DiskUsage.rsrc && mimeset -f $@

clean:
	rm -f NocturneDiskUsage DiskUsage.rsrc
