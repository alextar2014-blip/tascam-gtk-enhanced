MODULES := gtkmm-3.0 alsa libxml++-2.6
OBJECTS := $(patsubst src/%.cpp,build/%.o,$(wildcard src/*.cpp))
STYLES := $(addprefix data/style-,100.css 125.css 150.css 200.css)
INCLUDES := $(shell pkg-config --cflags $(MODULES))
LDLIBS := $(shell pkg-config --libs $(MODULES)) -pthread
CXXFLAGS ?= -O2

.PHONY: all clean install uninstall test
all: build/mixer data/gschemas.compiled $(STYLES)
	chmod +x tascam-gtk-enhanced

build:
	mkdir -p $@

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) -Isrc $(INCLUDES) -std=c++17 $(CXXFLAGS) -Wno-write-strings -Wno-deprecated-declarations -pthread -MMD -MP -c $< -o $@

build/mixer: $(OBJECTS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

data/gschemas.compiled: data/org.tascamgtk.Enhanced.gschema.xml
	glib-compile-schemas --strict data

data/style-%.css: data/tascam-gtk.css packaging/styles.py
	python3 -I -B packaging/styles.py $*

install: all
	python3 -I -B install.py

uninstall:
	python3 -I -B install.py --remove

test: all
	python3 -I -B tests/smoke.py

clean:
	rm -f build/*.o build/*.d build/mixer data/gschemas.compiled $(STYLES)

-include $(OBJECTS:.o=.d)

