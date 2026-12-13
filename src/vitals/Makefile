ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: Vitals
Vitals: Vitals.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lbnetapi -ltracker
	rc -o Vitals.rsrc Vitals.rdef && xres -o $@ Vitals.rsrc
clean:
	rm -f Vitals Vitals.rsrc
