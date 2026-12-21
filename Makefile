PREFIX ?= /usr/local
CXXFLAGS ?= -O2
ifeq ($(shell uname),Darwin)
SRC = src/mac.mm
FLAGS = -fobjc-arc -DGL_SILENCE_DEPRECATION -framework Cocoa -framework OpenGL -framework Carbon -framework QuartzCore
else
SRC = src/linux.cpp
FLAGS = -lGL -lX11 -lXext
endif

reef: $(SRC) $(wildcard src/*.hpp)
	$(CXX) $(CXXFLAGS) -std=c++17 -Wall $(SRC) $(FLAGS) -o $@

install: reef
	install -d "$(DESTDIR)$(PREFIX)/bin"
	install -m 755 reef "$(DESTDIR)$(PREFIX)/bin/reef"

test: src/test.cpp $(wildcard src/*.hpp)
	$(CXX) $(CXXFLAGS) -std=c++17 -Wall -UNDEBUG src/test.cpp -o reef-test
	./reef-test

.PHONY: install test

.PHONY: app
app: reef
	mkdir -p Reef.app/Contents/MacOS
	cp Info.plist Reef.app/Contents/
	cp reef Reef.app/Contents/MacOS/
	codesign --force --sign - Reef.app
