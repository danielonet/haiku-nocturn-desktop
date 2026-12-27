ROOT ?= ../..
include $(ROOT)/src/Makefile.common
SOURCES = Settings.cpp SettingsApp.cpp SettingsWindow.cpp SettingsPages.cpp \
	SettingsBackgrounds.cpp SettingsWeatherPage.cpp SettingsActions.cpp SettingsDefs.cpp \
	SettingsDrawing.cpp InstallJob.cpp InstallOutput.cpp PageItem.cpp IconView.cpp FlagView.cpp \
	ProgressBar.cpp SaverTestView.cpp SaverTestWindow.cpp SplashView.cpp WelcomeWindow.cpp \
	ToggleSwitch.cpp ThumbnailView.cpp ThemeRow.cpp PlacePicker.cpp \
	OptionalApps.cpp OptionalAppsWindow.cpp \
	$(ROOT)/src/depot/InstallProgress.cpp $(ROOT)/src/depot/InstallDetailsWindow.cpp
CXXFLAGS += -I$(ROOT)/src/depot -I$(ROOT)/src/settings
all: NocturneSettings
NocturneSettings: $(SOURCES) $(COMMON) $(ROOT)/src/common/NocturneApps.cpp NocturneSettings.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -ltracker -ltranslation -lscreensaver
	rc -o NocturneSettings.rsrc NocturneSettings.rdef && xres -o $@ NocturneSettings.rsrc && mimeset -f $@
SettingsTest: SettingsTest.cpp InstallOutput.cpp SettingsActions.cpp SettingsDefs.cpp OptionalApps.cpp
	$(CXX) $(CXXFLAGS) -o $@ SettingsTest.cpp InstallOutput.cpp SettingsActions.cpp SettingsDefs.cpp OptionalApps.cpp $(COMMON) $(ROOT)/src/common/NocturneApps.cpp -lbe -ltracker
test: SettingsTest SettingsWindowsTest
	./SettingsTest
	./SettingsWindowsTest
SettingsWindowsTest: SettingsWindowsTest.cpp $(filter-out Settings.cpp,$(SOURCES)) $(COMMON) $(ROOT)/src/common/NocturneApps.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -ltracker -ltranslation -lscreensaver

clean:
	rm -f NocturneSettings NocturneSettings.rsrc SettingsTest SettingsWindowsTest
