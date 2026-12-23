ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: nocturne_apply
nocturne_apply: nocturne_apply.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
clean:
	rm -f nocturne_apply nocturne_look nocturne_wallpaper nocturne_icons nocturne_groups nocturne_sysicons
all: nocturne_look nocturne_wallpaper nocturne_icons nocturne_groups nocturne_sysicons
nocturne_sysicons: nocturne_sysicons.cpp $(ROOT)/src/common/NocturneSystemIcons.cpp $(ROOT)/src/common/NocturneFileIcons.cpp $(ROOT)/src/common/NocturneSettings.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
nocturne_groups: nocturne_groups.cpp $(ROOT)/src/common/NocturneApps.cpp $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneSystemIcons.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -ltracker
nocturne_look: nocturne_look.cpp $(ROOT)/src/common/NocturneSettings.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
nocturne_wallpaper: nocturne_wallpaper.cpp
	$(CXX) $(CXXFLAGS) -I/boot/system/develop/headers/os -o $@ $< -lbe
nocturne_icons: nocturne_icons.cpp
	$(CXX) $(CXXFLAGS) -std=c++11 -o $@ $< -lbe
