ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneFolderGuard
SOURCES = FolderGuard.cpp FolderGuardApp.cpp FolderGuardLogic.cpp
LIBS = -lbe

NocturneFolderGuard: $(SOURCES) FolderGuard.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) $(LIBS)
	rc -o FolderGuard.rsrc FolderGuard.rdef && xres -o $@ FolderGuard.rsrc && mimeset -f $@

test: FolderGuardTest
	./FolderGuardTest

FolderGuardTest: FolderGuardTest.cpp FolderGuardLogic.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f NocturneFolderGuard FolderGuard.rsrc FolderGuardTest
