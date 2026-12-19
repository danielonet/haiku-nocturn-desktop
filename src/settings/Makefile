ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneSettings
NocturneSettings: NocturneSettings_app.cpp PlacePicker.cpp $(COMMON) $(ROOT)/src/common/NocturneApps.cpp NocturneSettings.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -ltracker -ltranslation -lscreensaver
	rc -o NocturneSettings.rsrc NocturneSettings.rdef && xres -o $@ NocturneSettings.rsrc && mimeset -f $@
clean:
	rm -f NocturneSettings NocturneSettings.rsrc
