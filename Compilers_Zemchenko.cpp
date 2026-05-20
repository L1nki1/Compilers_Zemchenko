#include "11_E.hpp"
#include "12DFA.hpp"
#include "1_3_NFA.hpp"
#include "1_4lexspec.hpp"
#include "1_5_tests.hpp"
#include "1_6_LALR.hpp"
#include "1_7_semantics2.hpp"
#include "1_8_codegen.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
    void printUsage(const char* exe) {
        std::cout
            << "Usage: " << exe << " [all|regex|dfa|nfa|lexspec|rda|lalr|semantics|codegen] [--debug]\n"
            << "       " << exe << " source <file> [--rda|--lalr] [--debug]\n"
            << "       " << exe << " rda-file <file>\n"
            << "       " << exe << " lalr-file <file> [--debug]\n\n"
            << "Stages:\n"
            << "  regex      - regular expression tests\n"
            << "  dfa        - deterministic finite automaton tests\n"
            << "  nfa        - nondeterministic finite automaton tests\n"
            << "  lexspec    - token specification lexer demo\n"
            << "  rda        - recursive descent parser + AST printer\n"
            << "  lalr       - LALR(1) parser generator + shift/reduce parser\n"
            << "  semantics  - semantic analyzer for typed AST\n"
            << "  codegen    - MASM code generation for typed AST\n"
            << "  all        - run every stage in order\n"
            << "  source     - parse a program from a text file and print AST\n";
    }

    bool hasArg(int argc, char** argv, const std::string& value) {
        for (int i = 1; i < argc; ++i) {
            if (std::string(argv[i]) == value) return true;
        }
        return false;
    }

    void printSection(const std::string& name) {
        std::cout << "\n========================================\n";
        std::cout << name << "\n";
        std::cout << "========================================\n";
    }

    std::string readTextFile(const std::string& path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            throw std::runtime_error("Cannot open source file: " + path);
        }

        std::ostringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }
}

int main(int argc, char** argv) {
    const std::string mode = (argc >= 2 && argv[1][0] != '-') ? argv[1] : "all";
    const bool debug = hasArg(argc, argv, "--debug");

    if (mode == "help" || mode == "--help" || mode == "-h") {
        printUsage(argv[0]);
        return 0;
    }

    if (mode == "source" || mode == "rda-file" || mode == "lalr-file") {
        if (argc < 3) {
            std::cout << "Missing source file path.\n\n";
            printUsage(argv[0]);
            return 1;
        }

        try {
            const std::string path = argv[2];
            const std::string src = readTextFile(path);
            const bool useLALR = (mode == "lalr-file") || (mode == "source" && hasArg(argc, argv, "--lalr"));

            if (useLALR) {
                printSection("Source file -> LALR parser -> AST");
                return runParseLALRSource(src, debug);
            }

            printSection("Source file -> RDA parser -> AST");
            return runParseSource(src);
        }
        catch (const std::exception& e) {
            std::cout << "FAILED: " << e.what() << "\n";
            return 1;
        }
    }

    if (mode == "regex" || mode == "all") {
        printSection("1.1 Regex");
        runRegex();
    }

    if (mode == "dfa" || mode == "all") {
        printSection("1.2 DFA");
        runDFA();
    }

    if (mode == "nfa" || mode == "all") {
        printSection("1.3 NFA");
        runNFA();
    }

    if (mode == "lexspec" || mode == "all") {
        printSection("1.4 Lexical specification");
        runLexer();
    }

    if (mode == "rda" || mode == "all") {
        printSection("1.5 Recursive descent parser");
        runParse();
    }

    if (mode == "lalr" || mode == "all") {
        printSection("1.6 LALR parser");
        runParseLALR(debug);
    }

    if (mode == "semantics" || mode == "all") {
        printSection("1.7 Semantic analysis");
        runSemantics2();
    }

    if (mode == "codegen" || mode == "all") {
        printSection("1.8 Code generation");
        runCodegen();
    }

    const std::vector<std::string> known = {
        "all", "regex", "dfa", "nfa", "lexspec", "rda", "lalr", "semantics", "codegen",
        "source", "rda-file", "lalr-file"
    };
    for (const auto& item : known) {
        if (mode == item) return 0;
    }

    std::cout << "Unknown mode: " << mode << "\n\n";
    printUsage(argv[0]);
    return 1;
}
