ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneUninstall
NocturneUninstall: Uninstall.cpp Uninstall.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe
	rc -o NocturneUninstall.rsrc Uninstall.rdef && xres -o $@ NocturneUninstall.rsrc && mimeset -f $@
clean:
	rm -f NocturneUninstall NocturneUninstall.rsrc
