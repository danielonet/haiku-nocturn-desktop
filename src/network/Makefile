ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: NocturneNetwork
SOURCES = Network.cpp NetworkApp.cpp NetworkWindow.cpp InterfaceWindow.cpp WifiWindow.cpp WifiItem.cpp \
	CardListView.cpp NetworkCards.cpp NetworkConfig.cpp NetworkFiles.cpp NetworkServices.cpp \
	NetworkText.cpp NetworkWifi.cpp WifiNetworks.cpp $(ROOT)/src/common/NocturneDrawing.cpp \
	$(ROOT)/src/common/NocturneFormat.cpp

NocturneNetwork: $(SOURCES) Network.rdef
	$(CXX) $(CXXFLAGS) -o $@ $(filter-out %.rdef %.h,$^) -lbe -lbnetapi -lnetwork -ltracker
	rc -o Network.rsrc Network.rdef && xres -o $@ Network.rsrc && mimeset -f $@
test: NetworkTest NetworkWindowsTest WifiNetworksTest
	./NetworkTest
	./WifiNetworksTest
	./NetworkWindowsTest

NetworkTest: NetworkTest.cpp NetworkText.cpp NetworkConfig.cpp NetworkServices.cpp NetworkFiles.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lnetwork

NetworkWindowsTest: NetworkWindowsTest.cpp $(filter-out Network.cpp,$(SOURCES))
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lbnetapi -lnetwork -ltracker

WifiNetworksTest: WifiNetworksTest.cpp WifiNetworks.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ -lbe -lbnetapi -lnetwork

clean:
	rm -f NocturneNetwork Network.rsrc NetworkTest NetworkWindowsTest WifiNetworksTest
