ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneFiles
SOURCES = Files.cpp FilesApp.cpp FilesWindow.cpp FolderView.cpp FolderListing.cpp FilesLogic.cpp \
	FolderOperations.cpp NameDialog.cpp PathBarView.cpp PlacesView.cpp RecentList.cpp StatusBarView.cpp \
	PreviewView.cpp ImagePreviewView.cpp AudioPreviewView.cpp \
	$(ROOT)/src/player/PlayerEngine.cpp $(ROOT)/src/player/PlayerAudio.cpp \
	$(ROOT)/src/player/PlayerLibrary.cpp \
	$(ROOT)/src/player/SliderView.cpp $(ROOT)/src/player/TransportButton.cpp \
	$(ROOT)/src/player/VuMeterView.cpp \
	$(ROOT)/src/common/NocturneDrawing.cpp $(ROOT)/src/common/NocturneFormat.cpp \
	$(ROOT)/src/common/NocturneSettings.cpp
LOGIC = FilesLogic.cpp FolderListing.cpp $(ROOT)/src/common/NocturneFormat.cpp
LIBS = -lbe -ltracker -lmedia -ltranslation
CXXFLAGS += -I$(ROOT)/src/player

NocturneFiles: $(SOURCES) Files.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(LIBS)
	rc -o Files.rsrc Files.rdef && xres -o $@ Files.rsrc && mimeset -f $@

test: FilesTest FilesWindowsTest FolderOperationsTest
	./FilesTest
	./FilesWindowsTest
	./FolderOperationsTest

FilesTest: FilesTest.cpp $(LOGIC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

FilesWindowsTest: FilesWindowsTest.cpp $(filter-out Files.cpp,$(SOURCES))
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

FolderOperationsTest: FolderOperationsTest.cpp FolderOperations.cpp $(LOGIC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f NocturneFiles Files.rsrc FilesTest FilesWindowsTest FolderOperationsTest
