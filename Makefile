CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic

TARGET := compilers_zemchenko
SOURCES := \
	11_E.cpp \
	12DFA.cpp \
	1_3_NFA.cpp \
	1_4lexspec.cpp \
	1_5_ast_printer.cpp \
	1_5_tests.cpp \
	1_6_LALR.cpp \
	1_7_semantics2.cpp \
	1_8_codegen.cpp \
	Compilers_Zemchenko.cpp

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET) all

clean:
	rm -f $(TARGET)
