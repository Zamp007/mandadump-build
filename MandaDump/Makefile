# Build on macOS with Xcode command line tools (not built here).
#   make            -> MandaDump.dylib (arm64, iOS 13+)
SDK    := $(shell xcrun --sdk iphoneos --show-sdk-path)
CXX    := $(shell xcrun --sdk iphoneos --find clang++)
OUT    := MandaDump.dylib

$(OUT): MandaDump.cpp
	$(CXX) -isysroot $(SDK) -arch arm64 -miphoneos-version-min=13.0 \
	  -std=c++20 -O2 -fvisibility=hidden -dynamiclib \
	  -install_name @rpath/$(OUT) -o $(OUT) MandaDump.cpp
	codesign -f -s - $(OUT)

clean:
	rm -f $(OUT)
