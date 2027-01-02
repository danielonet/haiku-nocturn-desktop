ROOT ?= ../..
HS ?= /boot/home/haiku-src
all: NocturneControlLook
NocturneControlLook: NocturneControlLook.cpp NocturneControlLook.h
	g++ -O2 -fPIC -shared -Wno-multichar -I$(ROOT)/src/common -I/boot/system/develop/headers/private/interface -I/boot/system/develop/headers/private/shared -o $@ NocturneControlLook.cpp -lbe -lstdc++ -lsupc++
# Not overwritten in place: a loaded control look is memory mapped by every app.
# New copies take effect in apps started after the change.
install: NocturneControlLook
	mkdir -p ~/config/non-packaged/add-ons/control_look
	rm -f ~/config/non-packaged/add-ons/control_look/NocturneControlLook
	cp NocturneControlLook ~/config/non-packaged/add-ons/control_look/NocturneControlLook
clean:
	rm -f NocturneControlLook
