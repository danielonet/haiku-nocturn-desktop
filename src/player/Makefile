ROOT ?= ../..
include $(ROOT)/src/Makefile.common
SOURCES = Player.cpp PlayerApp.cpp PlayerWindow.cpp PlayerEngine.cpp PlayerAudio.cpp \
	PlayerLibrary.cpp SongListView.cpp SongItem.cpp GroupItem.cpp SliderView.cpp \
	TransportButton.cpp DividerView.cpp TabStrip.cpp VuMeterView.cpp CoverView.cpp ScanJob.cpp CoverJob.cpp \
	$(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneCovers.cpp \
	$(ROOT)/src/common/NocturneDrawing.cpp
all: NocturnePlayer
NocturnePlayer: $(SOURCES) Player.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(SOURCES) -lbe -lmedia -ltranslation
	rc -o Player.rsrc Player.rdef && xres -o $@ Player.rsrc && mimeset -f $@
PlayerTest: PlayerTest.cpp PlayerLibrary.cpp
	$(CXX) $(CXXFLAGS) -o $@ PlayerTest.cpp PlayerLibrary.cpp -lbe
PlayerAudioTest: PlayerAudioTest.cpp PlayerAudio.cpp
	$(CXX) $(CXXFLAGS) -o $@ PlayerAudioTest.cpp PlayerAudio.cpp -lbe
test: PlayerTest PlayerAudioTest PlayerWindowsTest
	./PlayerTest
	./PlayerAudioTest
	./PlayerWindowsTest
PlayerWindowsTest: PlayerWindowsTest.cpp $(filter-out Player.cpp,$(SOURCES))
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lmedia -ltranslation

clean:
	rm -f NocturnePlayer PlayerTest PlayerAudioTest Player.rsrc PlayerWindowsTest
