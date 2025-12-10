.PHONY: all

all: libs shaders
libs: alsa openssl shaderc glslang pulse pipewire wayland xcb xcb_ewmh harfbuzz freetype egl gles waylandegl gl
shaders: kibitz
regenlibs: regenalsa

alsa: alsa.xml
	python3 inkwell.py alsa.xml --headerpath ../dbc/include/dbc/platform/linux/lib/alsa.h --sourcepath ../dbc/src/platform/linux/lib/alsa.c --includepath dbc/platform/linux/lib/alsa.h

openssl: openssl.xml
	python3 inkwell.py openssl.xml --headerpath ../dbc/include/dbc/platform/linux/lib/openssl.h --sourcepath ../dbc/src/platform/linux/lib/openssl.c --includepath dbc/platform/linux/lib/openssl.h

shaderc: shaderc.xml
	python3 inkwell.py shaderc.xml --headerpath ../dbc/include/dbc/platform/linux/lib/shaderc.h --sourcepath ../dbc/src/platform/linux/lib/shaderc.c --includepath dbc/platform/linux/lib/shaderc.h

glslang: glslang.xml
	python3 inkwell.py glslang.xml --headerpath ../dbc/include/dbc/platform/linux/lib/glslang.h --sourcepath ../dbc/src/platform/linux/lib/glslang.c --includepath dbc/platform/linux/lib/glslang.h

pulse: pulse.xml
	python3 inkwell.py pulse.xml --headerpath ../dbc/include/dbc/platform/linux/lib/pulse.h --sourcepath ../dbc/src/platform/linux/lib/pulse.c --includepath dbc/platform/linux/lib/pulse.h

pipewire: pipewire.xml
	python3 inkwell.py pipewire.xml --headerpath ../dbc/include/dbc/platform/linux/lib/pipewire.h --sourcepath ../dbc/src/platform/linux/lib/pipewire.c --includepath dbc/platform/linux/lib/pipewire.h

wayland: wayland.xml
	python3 inkwell.py wayland.xml --headerpath ../dbc/include/dbc/platform/linux/lib/wayland.h --sourcepath ../dbc/src/platform/linux/lib/wayland.c --includepath dbc/platform/linux/lib/wayland.h

waylandegl: waylandegl.xml
	python3 inkwell.py waylandegl.xml --headerpath ../dbc/include/dbc/platform/linux/lib/waylandegl.h --sourcepath ../dbc/src/platform/linux/lib/waylandegl.c --includepath dbc/platform/linux/lib/waylandegl.h

xcb: xcb.xml
	python3 inkwell.py xcb.xml --headerpath ../dbc/include/dbc/platform/linux/lib/xcb.h --sourcepath ../dbc/src/platform/linux/lib/xcb.c --includepath dbc/platform/linux/lib/xcb.h

xcb_ewmh: xcb_ewmh.xml
	python3 inkwell.py xcb_ewmh.xml --headerpath ../dbc/include/dbc/platform/linux/lib/xcb_ewmh.h --sourcepath ../dbc/src/platform/linux/lib/xcb_ewmh.c --includepath dbc/platform/linux/lib/xcb_ewmh.h

harfbuzz: harfbuzz.xml
	python3 inkwell.py harfbuzz.xml --headerpath ../dbc/include/dbc/lib/harfbuzz.h --sourcepath ../dbc/src/lib/harfbuzz.c --includepath dbc/lib/harfbuzz.h

freetype: freetype.xml
	python3 inkwell.py freetype.xml --headerpath ../dbc/include/dbc/lib/freetype.h --sourcepath ../dbc/src/lib/freetype.c --includepath dbc/lib/freetype.h

egl: egl.xml
	python3 inkwell.py egl.xml --headerpath ../dbc/include/dbc/lib/egl.h --sourcepath ../dbc/src/lib/egl.c --includepath dbc/lib/egl.h

gles: gl.xml
	python3 inkwell.py --inputtype gl --headerpath ../dbc/include/dbc/lib/gles.h --sourcepath ../dbc/src/lib/gles.c --includepath dbc/lib/gles.h gl.xml

gl: gl.xml
	python3 inkwell.py --inputtype gl --glprofile GL_VERSION_4_5 --headerpath ../dbc/include/dbc/lib/gl.h --sourcepath ../dbc/src/lib/gl.c --includepath dbc/lib/gl.h gl.xml

kibitz: kibitz.py
	python3 kibitz.py
