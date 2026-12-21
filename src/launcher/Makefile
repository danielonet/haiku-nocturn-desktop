ROOT ?= ../..
include $(ROOT)/src/Makefile.common
SOURCES = Launcher.cpp LauncherApp.cpp LauncherWindow.cpp ResultView.cpp FolderView.cpp \
	InputView.cpp BackView.cpp LauncherActions.cpp LauncherColors.cpp LauncherDefs.cpp \
	LauncherIcons.cpp LauncherSearch.cpp ScanJob.cpp SearchJob.cpp \
	$(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneApps.cpp \
	$(ROOT)/src/common/NocturneSystemIcons.cpp $(ROOT)/src/common/NocturneDrawing.cpp
all: NocturneLauncher
NocturneLauncher: $(SOURCES) $(ROOT)/src/common/GlassPanel.h NocturneLauncher.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(SOURCES) -lbe -ltracker
	rc -o NocturneLauncher.rsrc NocturneLauncher.rdef && xres -o $@ NocturneLauncher.rsrc && mimeset -f $@
LauncherTest: LauncherTest.cpp LauncherActions.cpp LauncherSearch.cpp LauncherDefs.cpp
	$(CXX) $(CXXFLAGS) -o $@ LauncherTest.cpp LauncherActions.cpp LauncherSearch.cpp LauncherDefs.cpp -lbe
test: LauncherTest
	./LauncherTest
clean:
	rm -f NocturneLauncher NocturneLauncher.rsrc LauncherTest
