ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: nocturne_apply
nocturne_apply: nocturne_apply.cpp ApplyArguments.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
clean:
	rm -f nocturne_apply nocturne_look nocturne_wallpaper nocturne_icons nocturne_groups nocturne_sysicons ApplyTest
all: nocturne_look nocturne_wallpaper nocturne_icons nocturne_groups nocturne_sysicons
nocturne_sysicons: nocturne_sysicons.cpp $(ROOT)/src/common/NocturneSystemIcons.cpp $(ROOT)/src/common/NocturneFileIcons.cpp $(ROOT)/src/common/NocturneFileIconTable.cpp $(ROOT)/src/common/NocturneSettings.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
nocturne_groups: nocturne_groups.cpp $(ROOT)/src/common/NocturneApps.cpp $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneSystemIcons.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -ltracker
nocturne_look: nocturne_look.cpp LookArguments.cpp $(ROOT)/src/common/NocturneSettings.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe
nocturne_wallpaper: nocturne_wallpaper.cpp WallpaperInfo.cpp
	$(CXX) $(CXXFLAGS) -I/boot/system/develop/headers/os -o $@ $^ -lbe
nocturne_icons: nocturne_icons.cpp IconBackup.cpp IconLayout.cpp PoseInfo.cpp
	$(CXX) $(CXXFLAGS) -std=c++11 -o $@ $^ -lbe
ApplyTest: ApplyTest.cpp ApplyArguments.cpp LookArguments.cpp IconBackup.cpp IconLayout.cpp \
		PoseInfo.cpp WallpaperInfo.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -I/boot/system/develop/headers/os -o $@ $^ -lbe
test: ApplyTest
	./ApplyTest
