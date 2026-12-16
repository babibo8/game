CXX := xcrun clang++
BASE := -mmacosx-version-min=13.0 -std=c++20 -O2 -Wall -Wextra -Isrc
MAC := -fobjc-arc -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore -framework CoreText -framework AVFoundation
APP := 最后一班列车.app
BIN := $(APP)/Contents/MacOS/LastTrain

.PHONY: all run preview test
all: $(APP)/Contents/_CodeSignature/CodeResources

build/LastTrain: $(wildcard src/*) Makefile
	mkdir -p build
	$(CXX) $(BASE) src/main.mm src/save.cpp $(MAC) -o $@

$(APP)/Contents/_CodeSignature/CodeResources: build/LastTrain build/Train.icns Info.plist $(wildcard assets/*.png)
	mkdir -p $(APP)/Contents/{Resources,MacOS}
	cp build/LastTrain $(BIN)
	cp build/Train.icns $(filter-out assets/icon.png assets/places.png,$(wildcard assets/*.png)) $(APP)/Contents/Resources/
	cp Info.plist $(APP)/Contents/
	codesign --force --sign - $(APP)

run: all
	open $(APP)

preview: all
	mkdir -p build/preview
	$(BIN) --preview build/preview

test:
	mkdir -p build
	$(CXX) $(BASE) tests/journey.cpp src/save.cpp -o build/tests
	build/tests

build/Train.icns: assets/icon.png
	mkdir -p build/Train.iconset
	for i in 16 32 128 256 512; do sips -z $$i $$i $< --out build/Train.iconset/icon_$${i}x$${i}.png >/dev/null; j=$$((2*i)); sips -z $$j $$j $< --out build/Train.iconset/icon_$${i}x$${i}@2x.png >/dev/null; done
	iconutil -c icns build/Train.iconset -o $@

.PHONY: smoke
smoke:
	mkdir -p build/smoke
	$(CXX) $(BASE) tests/controls.mm src/save.cpp $(MAC) -o build/controls
	build/controls
