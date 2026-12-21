ROOT ?= ../..
include $(ROOT)/src/Makefile.common
TESTSOURCES = NocturneCommonTest.cpp NocturneSettings.cpp NocturneApps.cpp NocturneWeather.cpp \
	NocturneWeatherParse.cpp NocturneUpdates.cpp NocturnePalette.cpp NocturneFormat.cpp \
	NocturneDrawing.cpp NocturneFonts.cpp NocturneSystemIcons.cpp NocturneTerminal.cpp
NocturneCommonTest: $(TESTSOURCES)
	$(CXX) $(CXXFLAGS) -I. -o $@ $(TESTSOURCES) -lbe -ltracker -lpackage
test: NocturneCommonTest
	./NocturneCommonTest
clean:
	rm -f NocturneCommonTest
