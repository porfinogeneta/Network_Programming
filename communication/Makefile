# Compiler to use
CXX = g++
# Compiler flags
CXXFLAGS = -Wall -Wextra -g -std=c++11
# Source files
SRCS = main.cpp SelectiveClient.cpp utils.cpp Frame.cpp
# Directory for object files
BUILD_DIR = build
# Object files (prepending the build directory)
OBJS = $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SRCS))
# Executable name
TARGET = transport

# Default target: depends on the executable
all: $(TARGET)

# Rule to build the executable: depends on the object files
# Ensure the build directory exists before linking
$(TARGET): $(OBJS) | $(BUILD_DIR)
	$(CXX) $(OBJS) -o $(TARGET) $(CXXFLAGS)

# Rule to create the build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Pattern rule to compile .cpp files into .o files inside the build directory
# Depends on the source file and ensures the build directory exists
$(BUILD_DIR)/%.o: %.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Phony targets
.PHONY: all clean distclean

# Clean up only object files
clean:
	rm -f $(OBJS)
	rm -rf $(BUILD_DIR)

# Clean everything: object files, executable, and build directory if empty
distclean: clean
	rm -f $(TARGET)
	rm -f $(OBJS)
	rm -rf $(BUILD_DIR)