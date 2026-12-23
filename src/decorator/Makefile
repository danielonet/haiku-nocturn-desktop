ROOT ?= ../..
HS ?= /boot/home/haiku-src
INC = -I$(ROOT)/src/common -iquote $(HS)/src/servers/app -I$(HS)/headers/private -idirafter $(HS)/src/servers/app -idirafter $(HS)/src/servers/app/decorator -idirafter $(HS)/src/servers/app/drawing -idirafter $(HS)/src/servers/app/drawing/Painter -idirafter $(HS)/src/servers/app/font -idirafter $(HS)/src/servers/app/stackandtile -I$(HS)/headers/private/app -I$(HS)/headers/private/shared -I$(HS)/headers/private/interface -I$(HS)/headers/private/graphics -I$(HS)/headers/libs/agg -I/boot/system/develop/headers/freetype2 -I/boot/system/develop/headers/private/app -I/boot/system/develop/headers/private/shared
all: NocturneDecorator
NocturneDecorator: NocturneDecorator.cpp AppIconCache.cpp AppIconCache.h NocturneDecorator.h
	g++ -O2 -fPIC -shared -Wno-multichar -Wno-unused-but-set-variable $(INC) -o $@ NocturneDecorator.cpp AppIconCache.cpp /boot/system/servers/app_server -lbe -lstdc++ -lsupc++
# Never overwrite a decorator that app_server has loaded: that crashes app_server.
# Switch to the built-in one, replace the file (remove first so the old inode
# stays valid), then switch back.
install: NocturneDecorator
	-$(ROOT)/src/apply/nocturne_look decorator Default
	mkdir -p ~/config/non-packaged/add-ons/decorators
	rm -f ~/config/non-packaged/add-ons/decorators/Nocturne
	cp NocturneDecorator ~/config/non-packaged/add-ons/decorators/Nocturne
	$(ROOT)/src/apply/nocturne_look decorator Nocturne
clean:
	rm -f NocturneDecorator
