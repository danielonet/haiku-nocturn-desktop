ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneNetwork
NocturneNetwork: Network.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lbnetapi -ltracker
	rc -o Network.rsrc Network.rdef && xres -o $@ Network.rsrc
clean:
	rm -f NocturneNetwork Network.rsrc
