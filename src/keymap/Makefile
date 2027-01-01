ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneKeymap
SOURCES = Keymap.cpp KeymapApp.cpp KeymapWindow.cpp KeyboardView.cpp KeyboardLayout.cpp \
	KeymapBytes.cpp KeymapFiles.cpp $(ROOT)/src/common/Keymaps.cpp \
	$(ROOT)/src/common/NocturneDrawing.cpp $(ROOT)/src/common/NocturneSettings.cpp
LOGIC = KeyboardLayout.cpp KeymapBytes.cpp
# the 32-bit build (build32.sh) uses the secondary architecture's libraries: DEVLIB=.../lib/x86
DEVLIB ?= /boot/system/develop/lib
LIBS = -lbe -ltracker -L$(DEVLIB) -lshared

NocturneKeymap: $(SOURCES) Keymap.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(LIBS)
	rc -o Keymap.rsrc Keymap.rdef && xres -o $@ Keymap.rsrc && mimeset -f $@
test: KeymapTest KeymapWindowsTest KeymapFilesTest
	./KeymapTest
	./KeymapFilesTest
	./KeymapWindowsTest

KeymapTest: KeymapTest.cpp $(LOGIC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

KeymapWindowsTest: KeymapWindowsTest.cpp $(filter-out Keymap.cpp,$(SOURCES))
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

KeymapFilesTest: KeymapFilesTest.cpp KeymapFiles.cpp KeymapBytes.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f KeymapFilesTest NocturneKeymap Keymap.rsrc KeymapTest KeymapWindowsTest
