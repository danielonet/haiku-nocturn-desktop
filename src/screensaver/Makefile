ROOT ?= ../..
include $(ROOT)/src/Makefile.common
SOURCES = NocturneSaver.cpp UnlockDialog.cpp UnlockLayout.cpp UnlockPainter.cpp \
	$(ROOT)/src/common/Keymaps.cpp $(ROOT)/src/common/NocturneDrawing.cpp \
	$(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneWeather.cpp \
	$(ROOT)/src/common/NocturneWeatherParse.cpp
HEADERS = UnlockDialog.h UnlockLayout.h UnlockPainter.h $(ROOT)/src/common/GlassPanel.h \
	$(ROOT)/src/common/Keymaps.h $(ROOT)/src/common/NocturneDrawing.h
all: Nocturne
Nocturne: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) -fPIC -shared -o $@ $(SOURCES) -lbe -lscreensaver -ltranslation
install: Nocturne
	mkdir -p "$$HOME/config/non-packaged/add-ons/Screen Savers"
	rm -f "$$HOME/config/non-packaged/add-ons/Screen Savers/Nocturne"
	cp Nocturne "$$HOME/config/non-packaged/add-ons/Screen Savers/Nocturne"
UnlockLayoutTest: UnlockLayoutTest.cpp UnlockLayout.cpp UnlockLayout.h
	$(CXX) $(CXXFLAGS) -o $@ UnlockLayoutTest.cpp UnlockLayout.cpp -lbe
test: UnlockLayoutTest
	./UnlockLayoutTest
clean:
	rm -f Nocturne UnlockLayoutTest
saver_test: saver_test.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< -lbe -lscreensaver
