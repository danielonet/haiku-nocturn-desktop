ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneFiles
SOURCES = Files.cpp FilesApp.cpp FilesWindow.cpp FolderView.cpp FolderListing.cpp FilesLogic.cpp \
	FolderOperations.cpp NameDialog.cpp PathBarView.cpp PlacesView.cpp RecentList.cpp StatusBarView.cpp \
	$(ROOT)/src/common/NocturneDrawing.cpp $(ROOT)/src/common/NocturneFormat.cpp \
	$(ROOT)/src/common/NocturneSettings.cpp
LOGIC = FilesLogic.cpp FolderListing.cpp $(ROOT)/src/common/NocturneFormat.cpp
LIBS = -lbe -ltracker

NocturneFiles: $(SOURCES) Files.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(LIBS)
	rc -o Files.rsrc Files.rdef && xres -o $@ Files.rsrc && mimeset -f $@

test: FilesTest
	./FilesTest

FilesTest: FilesTest.cpp $(LOGIC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f NocturneFiles Files.rsrc FilesTest
