ROOT ?= ../..
include $(ROOT)/src/Makefile.common
SOURCES = Dock.cpp DockApp.cpp DockWindow.cpp DockView.cpp DockIcons.cpp DockMenu.cpp \
	DockMagnifier.cpp LaunchTracker.cpp \
	DockWindows.cpp PopupMenuBuilder.cpp NetworkStatus.cpp BatterySampler.cpp BatteryLevel.cpp IconBoost.cpp MixerVolume.cpp \
	LoadMeter.cpp WeatherJob.cpp TopBarGlyphs.cpp TopBarView.cpp TopBarMenus.cpp \
	TopBarWeather.cpp TopBarWindow.cpp \
	PrinterAnswers.cpp PrinterEntry.cpp PrinterJob.cpp PrinterPopover.cpp PrinterServer.cpp PrinterView.cpp \
	$(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneWeather.cpp $(ROOT)/src/common/NocturneWeatherParse.cpp \
	$(ROOT)/src/common/NocturneUpdates.cpp $(ROOT)/src/common/NocturneSystemIcons.cpp \
	$(ROOT)/src/common/NocturneDrawing.cpp $(ROOT)/src/common/Keymaps.cpp
HEADERS = DockMagnifier.h BluetoothPopover.h GlassMenu.h NetworkPopover.h VolumePopover.h \
	$(ROOT)/src/common/GlassPanel.h
all: NocturneDock
NocturneDock: $(SOURCES) $(HEADERS) NocturneDock.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(SOURCES) -lbe -lbluetooth -lbnetapi -lnetwork -lmedia -lpackage -ltracker
	rc -o NocturneDock.rsrc NocturneDock.rdef && xres -o $@ NocturneDock.rsrc
	xres -o NocturneDockIcon.rsrc -x VICN NocturneDock.rsrc && resattr -o $@ NocturneDockIcon.rsrc
DockTest: DockTest.cpp DockWindows.cpp DockMagnifier.cpp LaunchTracker.cpp $(ROOT)/src/common/Keymaps.cpp
	$(CXX) $(CXXFLAGS) -o $@ DockTest.cpp DockWindows.cpp DockMagnifier.cpp LaunchTracker.cpp \
		$(ROOT)/src/common/Keymaps.cpp -lbe
test: DockTest DockWindowsTest BatteryLevelTest IconBoostTest PrinterTest
	./DockTest
	./BatteryLevelTest
	./IconBoostTest
	./PrinterTest
	./DockWindowsTest
DockWindowsTest: DockWindowsTest.cpp $(filter-out Dock.cpp,$(SOURCES)) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ DockWindowsTest.cpp $(filter-out Dock.cpp,$(SOURCES)) -lbe -lbluetooth -lbnetapi -lnetwork -lmedia -lpackage -ltracker

BatteryLevelTest: BatteryLevelTest.cpp BatteryLevel.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe

IconBoostTest: IconBoostTest.cpp IconBoost.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe

PrinterTest: PrinterTest.cpp PrinterAnswers.cpp PrinterEntry.cpp PrinterServer.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe

clean:
	rm -f NocturneDock NocturneDock.rsrc NocturneDockIcon.rsrc DockTest DockWindowsTest BatteryLevelTest IconBoostTest PrinterTest
