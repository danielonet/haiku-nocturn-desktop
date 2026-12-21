ROOT ?= ../..
include $(ROOT)/src/Makefile.common
all: Nocturne
Nocturne: NocturneSaver.cpp PasswordGlass.h $(ROOT)/src/common/GlassPanel.h $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneWeather.cpp $(ROOT)/src/common/NocturneWeatherParse.cpp
	$(CXX) $(CXXFLAGS) -fPIC -shared -o $@ NocturneSaver.cpp $(ROOT)/src/common/NocturneSettings.cpp $(ROOT)/src/common/NocturneWeather.cpp $(ROOT)/src/common/NocturneWeatherParse.cpp -lbe -lscreensaver -ltranslation
install: Nocturne
	mkdir -p "$$HOME/config/non-packaged/add-ons/Screen Savers"
	rm -f "$$HOME/config/non-packaged/add-ons/Screen Savers/Nocturne"
	cp Nocturne "$$HOME/config/non-packaged/add-ons/Screen Savers/Nocturne"
clean:
	rm -f Nocturne
saver_test: saver_test.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< -lbe -lscreensaver
