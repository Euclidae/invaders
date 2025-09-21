CXX = clang++
CXXFLAGS = -std=c++17 -I/usr/include/SDL3 -I/usr/include/glad
LDFLAGS = -lSDL3 -lGL -lstdc++
GLAD_SRC = /usr/src/glad.c

TARGET = invaders
SOURCES = main.cpp game.cpp sprites.cpp ui.cpp

all: $(TARGET)

$(TARGET): $(SOURCES) glad.o
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

glad.o: $(GLAD_SRC)
	clang -c $(GLAD_SRC) -I/usr/include/glad -o $@

clean:
	rm -f $(TARGET) glad.o

.PHONY: all clean

