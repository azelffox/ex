CXX := x86_64-w64-mingw32-g++
CXXFLAGS := -std=c++17 -O2 -municode -static -Wall -Wextra
LDLIBS := -lshell32 -luser32
TARGET = ex.exe
SOURCE = ex.cpp

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

clean:
	rm -f $(TARGET)

