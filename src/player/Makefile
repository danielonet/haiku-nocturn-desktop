ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturnePlayer
NocturnePlayer: Player.cpp Player.rdef
	$(CXX) $(CXXFLAGS) -o $@ Player.cpp $(ROOT)/src/common/NocturneSettings.cpp -lbe -lmedia
	rc -o Player.rsrc Player.rdef && xres -o $@ Player.rsrc && mimeset -f $@
clean:
	rm -f NocturnePlayer Player.rsrc
