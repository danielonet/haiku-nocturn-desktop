ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneNetwork
NocturneNetwork: Network.cpp Network.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -lbnetapi -lnetwork -ltracker
	rc -o Network.rsrc Network.rdef && xres -o $@ Network.rsrc && mimeset -f $@
clean:
	rm -f NocturneNetwork Network.rsrc
