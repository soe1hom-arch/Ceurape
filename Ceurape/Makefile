CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
TARGET ?= Ceurape

SRCS := \
	src/main.cpp \
	src/reader.cpp \
	src/verdict.cpp \
	src/avb_footer.cpp \
	src/fs_validator.cpp \
	src/boot_validator.cpp \
	src/super_validator.cpp

OBJS := $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) Ceurape Ceurape-linux-x86_64

.PHONY: all clean
