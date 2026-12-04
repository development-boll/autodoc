
# Makefile
#
#
#
# Notes
#
# Compiling is best done on M1/M2 Apple Notebook
# with actual mingw- crosscompiler for windows
#
# we can the generate: 
#	- apple 64 bit for intel
#	- apple 64 bit form arm64 (apple chip)
#	- win32 for intel
#	- win64 for intel (Currently we have no tcl83.dll for win64)
#
# 20221225 tb binary rename from autodoc(.exe) to autodocCmd(.exe)
# 20250223 tb start version 14 as GNU public version, remove all license stuff
# 20250621 tb add format generic XML and -r option to process any XML files
#
VERSION=14.10.1

LINUXOBJ=linux
WIN32OBJ=win32
WIN64OBJ=win64
MACOSOBJ=macos
MACOSARM=macos-arm64

# check platform we are running on

ifeq ($(OS),Windows_NT)
    platform := Windows
    target := $(WIN32OBJ)/autodocCmd.exe
else
    platform := $(shell uname -s)
    ifeq ($(platform),Darwin)
	arch := $(shell uname -p)
	ifeq ($(arch),arm)
	    target := $(MACOSOBJ)/autodocCmd $(MACOSARM)/autodocCmd $(WIN32OBJ)/autodocCmd.exe
	    win_target := $(WIN32OBJ)/autodocCmd.exe
	else
	    target := $(MACOSOBJ)/autodocCmd 
	endif
    else
	target := $(LINUXOBJ)/autodocCmd $(WIN32OBJ)/autodocCmd.exe
    endif
endif


LIBTCL=./linux/libtcl8.4.a
LIBMACTCL=libtcl8.4.a
DARWIN_X86=-arch x86_64 
DARWIN_ARM=-arch arm64


LINUX_OBJECTS= $(addprefix $(LINUXOBJ)/, autodoc.o render.o genopt.o  media.o data.o tcl.o dframes.o pdfgen.o frame.o fpdf.o pdf-font.o base64.o)
MACOS_OBJECTS= $(addprefix $(MACOSOBJ)/, autodoc.o render.o genopt.o  media.o data.o tcl.o dframes.o pdfgen.o frame.o fpdf.o pdf-font.o base64.o)
MACOS_OBJ_ARM= $(addprefix $(MACOSARM)/, autodoc.o render.o genopt.o  media.o data.o tcl.o dframes.o pdfgen.o frame.o fpdf.o pdf-font.o base64.o)
WIN32_OBJECTS= $(addprefix $(WIN32OBJ)/, autodoc.o render.o genopt.o  media.o data.o tcl.o dframes.o pdfgen.o frame.o fpdf.o pdf-font.o base64.o miniz.o) 
WIN64_OBJECTS= $(addprefix $(WIN64OBJ)/, autodoc.o render.o genopt.o  media.o data.o tcl.o dframes.o pdfgen.o frame.o fpdf.o pdf-font.o base64.o miniz.o)

$(LINUXOBJ)/%.o: %.cpp
	g++ -c -g -D'VERSION="$(VERSION)" ' -D'PLATFORM=$(platform)' $< -o $@

$(MACOSOBJ)/%.o: %.cpp
	g++ $(DARWIN_X86) -mmacosx-version-min=11.0 -c -D'VERSION="$(VERSION)"' -D'PLATFORM=$(platform)' $< -o $@

$(MACOSARM)/%.o: %.cpp
	g++ -c -D'VERSION="$(VERSION)"' -D'PLATFORM=$(platform)' $< -o $@

$(WIN32OBJ)/%.o: %.cpp
	i686-w64-mingw32-gcc -Dwin -D'VERSION="$(VERSION)"' -Wl,–subsystem,console -D'PLATFORM=$(platform)' -c $< -o $@

$(WIN64OBJ)/%.o: %.cpp
	x86_64-w64-mingw32-gcc -Dwin -D'VERSION="$(VERSION)"' -Wl,–subsystem,console -D'PLATFORM=$(platform)' -c $< -o $@

default: $(target)

	
$(LINUXOBJ)/autodocCmd: $(LINUX_OBJECTS) 
	g++ $(LDFLAGS) -L. $(LINUX_OBJECTS) -lz $(LIBTCL) -o $(LINUXOBJ)/autodocCmd 
	strip $(LINUXOBJ)/autodocCmd
	
$(MACOSOBJ)/autodocCmd: $(MACOS_OBJECTS) 
	g++ $(DARWIN_X86) -mmacosx-version-min=11.0 $(LDFLAGS) -L. $(MACOS_OBJECTS) -lz $(MACOSOBJ)/$(LIBMACTCL) -o $(MACOSOBJ)/autodocCmd
	strip $(MACOSOBJ)/autodocCmd
	
$(MACOSARM)/autodocCmd: $(MACOS_OBJ_ARM) 
	g++ $(LDFLAGS) -L. $(MACOS_OBJ_ARM) -lz $(MACOSARM)/$(LIBMACTCL) -o $(MACOSARM)/autodocCmd
	strip $(MACOSARM)/autodocCmd
	
$(WIN32OBJ)/autodocCmd.exe: $(WIN32_OBJECTS) 
	i686-w64-mingw32-gcc -static-libgcc -static-libstdc++ -Wl,-Bstatic -lstdc++ $(WIN32_OBJECTS) -lwsock32 win32/tcl83.dll -o $(WIN32OBJ)/autodocCmd.exe 
	i686-w64-mingw32-strip $(WIN32OBJ)/autodocCmd.exe

$(WIN64OBJ)/autodocCmd.exe: $(WIN64_OBJECTS) 
	x86_64-w64-mingw32-gcc -static-libgcc -static-libstdc++ -Wl,-Bstatic -lstdc++ $(WIN64_OBJECTS) -lwsock32 win64/tcl83.dll -o $(WIN64OBJ)/autodocCmd.exe 
	x86_64-w64-mingw32-strip $(WIN64OBJ)/autodocCmd.exe


xx: main.o linux/pdfgen.o linux/fpdf.o linux/pdf-font.o
	g++ -L. main.o linux/pdfgen.o linux/fpdf.o linux/pdf-font.o -lz $(LIBTCL) -o xx

clean:	
	rm -f $(LINUX_OBJECTS) $(WIN32_OBJECTS) $(WIN64_OBJECTS) $(MACOS_OBJECTS) $(MACOS_OBJ_ARM)

