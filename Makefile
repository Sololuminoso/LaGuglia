CXX = g++
CXXFLAGS = -O2 -Wall -Wextra

TARGET = build/LaGuglia2D.exe
SRCS = src/main.cpp src/engine2d.cpp src/audio.cpp src/sprites.cpp src/data.cpp src/map2d.cpp src/game2d.cpp
HDRS = src/types.hpp src/engine2d.hpp src/audio.hpp src/sprites.hpp src/data.hpp src/map2d.hpp src/game2d.hpp

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -mwindows $(SRCS) -lgdi32 -lwinmm -o $(TARGET)

clean:
	rm -rf build
