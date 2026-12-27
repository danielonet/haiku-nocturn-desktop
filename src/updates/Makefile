ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneUpdates
SOURCES = Updates.cpp UpdatesApp.cpp UpdatesWindow.cpp HeaderView.cpp ChipsView.cpp CardsView.cpp \
	CardOrder.cpp UpdatesDrawing.cpp UpdatesIcons.cpp UpdatesJobs.cpp UpdatesLabels.cpp

NocturneUpdates: $(SOURCES) $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneUpdates.cpp \
		$(ROOT)/src/common/NocturneOwnIcon.cpp Updates.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -lpackage -ltracker
	rc -o Updates.rsrc Updates.rdef && xres -o $@ Updates.rsrc && mimeset -f $@
test: UpdatesTest UpdatesWindowsTest
	./UpdatesTest
	./UpdatesWindowsTest

UpdatesTest: UpdatesTest.cpp CardOrder.cpp UpdatesLabels.cpp $(ROOT)/src/common/NocturneSettings.cpp \
		$(ROOT)/src/common/NocturneUpdates.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lpackage

UpdatesWindowsTest: UpdatesWindowsTest.cpp $(filter-out Updates.cpp,$(SOURCES)) $(ROOT)/src/common/NocturneSettings.cpp \
		$(ROOT)/src/common/NocturneUpdates.cpp $(ROOT)/src/common/NocturneOwnIcon.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lpackage -ltracker

clean:
	rm -f NocturneUpdates Updates.rsrc UpdatesTest UpdatesWindowsTest
