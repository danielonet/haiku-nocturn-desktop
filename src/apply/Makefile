ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: nocturne_apply
nocturne_apply: nocturne_apply.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
clean:
	rm -f nocturne_apply nocturne_look nocturne_wallpaper nocturne_icons
all: nocturne_look nocturne_wallpaper nocturne_icons
nocturne_look: nocturne_look.cpp $(ROOT)/src/common/NocturneSettings.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
nocturne_wallpaper: nocturne_wallpaper.cpp
	$(CXX) $(CXXFLAGS) -I/boot/system/develop/headers/os -o $@ $< -lbe
nocturne_icons: nocturne_icons.cpp
	$(CXX) $(CXXFLAGS) -std=c++11 -o $@ $< -lbe
