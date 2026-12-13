ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: Vitals
Vitals: Vitals.cpp Vitals.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -lbnetapi -ltracker
	rc -o Vitals.rsrc Vitals.rdef && xres -o $@ Vitals.rsrc
clean:
	rm -f Vitals Vitals.rsrc
