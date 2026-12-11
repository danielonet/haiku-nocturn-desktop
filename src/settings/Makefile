ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneSettings
NocturneSettings: NocturneSettings_app.cpp PlacePicker.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -ltranslation -lscreensaver
	rc -o NocturneSettings.rsrc NocturneSettings.rdef && xres -o $@ NocturneSettings.rsrc && mimeset -f $@
clean:
	rm -f NocturneSettings NocturneSettings.rsrc
