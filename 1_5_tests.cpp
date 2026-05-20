#include "1_5_lexer.hpp"
#include "1_5_parser.hpp"
#include "1_5_ast_printer.hpp"

#include <iostream>
#include <string>
#include <vector>

struct Test {
    std::string name;
    std::string src;
};

int runParse() {
    std::vector<Test> tests = {
        {
            "t1: precedence",
            R"(fn main(){ 1 + 2 * 3; })"
        },
        {
            "t2: parentheses",
            R"(fn main(){ (1 + 2) * 3; })"
        },
        {
            "t3: params + vars",
            R"(fn addMul(x,y){ x + y * 2; })"
        },
        {
            "t4: call",
            R"(fn f(x){ x * 2; } fn main(){ f(1 + 2*3); })"
        },
        {
            "t5: multiple args call",
            R"(fn g(a,b){ a + b; } fn main(){ g(10, 20*3); })"
        }
    };

    for (auto& t : tests) {
        try {
            Lexer lx(t.src);
            auto toks = lx.lexAll();
            Parser ps(std::move(toks));
            Program prog = ps.parserProgram();

            std::cout << "==============================\n";
            std::cout << t.name << "\n";
            printProgram(prog);
            std::cout << "OK\n";
        }
        catch (const std::exception& e) {
            std::cout << "==============================\n";
            std::cout << t.name << "\n";
            std::cout << "FAILED: " << e.what() << "\n";
        }
    }

    return 0;
}

int runParseSource(const std::string& src) {
    try {
        Lexer lx(src);
        auto toks = lx.lexAll();
        Parser ps(std::move(toks));
        Program prog = ps.parseProgram();

        printProgram(prog);
        std::cout << "OK\n";
        return 0;
    }
    catch (const std::exception& e) {
        std::cout << "FAILED: " << e.what() << "\n";
        return 1;
    }
}
