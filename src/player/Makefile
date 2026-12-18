ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturnePlayer
NocturnePlayer: Player.cpp Player.rdef $(ROOT)/src/common/NocturneCovers.cpp $(ROOT)/src/common/NocturneCovers.h
	$(CXX) $(CXXFLAGS) -o $@ Player.cpp $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneCovers.cpp -lbe -lmedia -ltranslation
	rc -o Player.rsrc Player.rdef && xres -o $@ Player.rsrc && mimeset -f $@
clean:
	rm -f NocturnePlayer Player.rsrc
