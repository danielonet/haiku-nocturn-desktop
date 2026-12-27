ROOT ?= ../..
include $(ROOT)/src/Makefile.common
SOURCES = Launcher.cpp LauncherApp.cpp LauncherWindow.cpp ResultView.cpp FolderView.cpp \
	InputView.cpp BackView.cpp LauncherActions.cpp LauncherColors.cpp LauncherDefs.cpp \
	LauncherIcons.cpp LauncherSearch.cpp ScanJob.cpp SearchJob.cpp HandbookDocument.cpp \
	HandbookIndex.cpp HandbookTextView.cpp HandbookWindow.cpp \
	$(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneApps.cpp \
	$(ROOT)/src/common/NocturneSystemIcons.cpp $(ROOT)/src/common/NocturneDrawing.cpp
all: NocturneLauncher
NocturneLauncher: $(SOURCES) $(ROOT)/src/common/GlassPanel.h NocturneLauncher.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(SOURCES) -lbe -ltracker
	rc -o NocturneLauncher.rsrc NocturneLauncher.rdef && xres -o $@ NocturneLauncher.rsrc && mimeset -f $@
LAUNCHER_LOGIC = LauncherActions.cpp LauncherSearch.cpp LauncherDefs.cpp HandbookDocument.cpp \
	HandbookIndex.cpp
LauncherTest: LauncherTest.cpp $(LAUNCHER_LOGIC)
	$(CXX) $(CXXFLAGS) -o $@ LauncherTest.cpp $(LAUNCHER_LOGIC) -lbe
test: LauncherTest LauncherWindowsTest
	./LauncherTest
	./LauncherWindowsTest
LauncherWindowsTest: LauncherWindowsTest.cpp $(filter-out Launcher.cpp,$(SOURCES))
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -ltracker

clean:
	rm -f NocturneLauncher NocturneLauncher.rsrc LauncherTest LauncherWindowsTest
