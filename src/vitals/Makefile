ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneVitals
SOURCES = Vitals.cpp VitalsApp.cpp VitalsWindow.cpp VitalsFormat.cpp VitalsDrawing.cpp History.cpp \
	GraphView.cpp StatsView.cpp SidebarItem.cpp ProcessItem.cpp ProcessRow.cpp ProcessHeader.cpp \
	FileSystemsView.cpp VitalsSampling.cpp AppItem.cpp AppsPanel.cpp InstalledApps.cpp $(ROOT)/src/common/NocturneDrawing.cpp \
	$(ROOT)/src/common/NocturneFormat.cpp

NocturneVitals: $(SOURCES) Vitals.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -lbnetapi -ltracker
	rc -o Vitals.rsrc Vitals.rdef && xres -o $@ Vitals.rsrc && mimeset -f $@
test: VitalsTest VitalsWindowsTest
	./VitalsTest
	./VitalsWindowsTest

VitalsTest: VitalsTest.cpp History.cpp ProcessRow.cpp VitalsFormat.cpp VitalsSampling.cpp InstalledApps.cpp \
		$(ROOT)/src/common/NocturneFormat.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe

VitalsWindowsTest: VitalsWindowsTest.cpp $(filter-out Vitals.cpp,$(SOURCES))
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lbnetapi -ltracker

clean:
	rm -f NocturneVitals Vitals.rsrc VitalsTest VitalsWindowsTest
