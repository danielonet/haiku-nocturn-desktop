ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneKeys
NocturneKeys: NocturneKeys.cpp
	$(CXX) $(CXXFLAGS) -shared -fPIC -o $@ $^ -lbe
clean:
	rm -f NocturneKeys
