CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
LDFLAGS ?=

TARGET := imgcheck
SRCS := src/main.cpp src/reader.cpp src/verdict.cpp src/fs_validator.cpp src/boot_validator.cpp src/super_validator.cpp
OBJS := $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) imgcheck-linux-x86_64 imgcheck-termux-aarch64

.PHONY: all clean
