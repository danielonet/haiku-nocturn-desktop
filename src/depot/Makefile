ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneDepot
SOURCES = Depot.cpp DepotApp.cpp DepotWindow.cpp HeaderView.cpp PackageGridView.cpp \
	DetailStrip.cpp DepotLoader.cpp DepotFetch.cpp PackageCatalog.cpp PackageFilter.cpp \
	IconArchive.cpp DepotDrawing.cpp InstallProgress.cpp InstallDetailsWindow.cpp
LOGIC = DepotFetch.cpp PackageCatalog.cpp PackageFilter.cpp IconArchive.cpp InstallProgress.cpp \
	$(ROOT)/src/settings/InstallOutput.cpp \
	$(ROOT)/src/common/NocturneWeatherParse.cpp
CXXFLAGS += -I$(ROOT)/src/settings
# the 32-bit build (build32.sh) uses the secondary architecture's libraries: DEVLIB=.../lib/x86
DEVLIB ?= /boot/system/develop/lib
LIBS = -lbe -lpackage -lz -L$(DEVLIB) -lshared

NocturneDepot: $(SOURCES) $(ROOT)/src/settings/InstallOutput.cpp \
		$(ROOT)/src/common/NocturneWeatherParse.cpp \
		$(ROOT)/src/common/NocturneDrawing.cpp $(ROOT)/src/common/NocturneOwnIcon.cpp \
		$(ROOT)/src/common/NocturneSettings.cpp Depot.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(LIBS)
	rc -o Depot.rsrc Depot.rdef && xres -o $@ Depot.rsrc && mimeset -f $@
test: DepotTest DepotWindowsTest
	./DepotTest
	./DepotWindowsTest

DepotTest: DepotTest.cpp $(LOGIC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

DepotWindowsTest: DepotWindowsTest.cpp $(filter-out Depot.cpp,$(SOURCES)) $(ROOT)/src/settings/InstallOutput.cpp \
		$(ROOT)/src/common/NocturneWeatherParse.cpp $(ROOT)/src/common/NocturneDrawing.cpp \
		$(ROOT)/src/common/NocturneOwnIcon.cpp $(ROOT)/src/common/NocturneSettings.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f NocturneDepot Depot.rsrc DepotTest DepotWindowsTest
