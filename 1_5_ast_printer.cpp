#include "1_5_ast_printer.hpp"
#include <iostream>

void printIndent(int n) {
    for (int i = 0; i < n; ++i) std::cout << "  ";
}

void printExpr(const Expr& e, int indent) {
    if (auto p = dynamic_cast<const IntExpr*>(&e)) {
        printIndent(indent);
        std::cout << "Int(" << p->value << ")\n";
        return;
    }
    if (auto p = dynamic_cast<const VarExpr*>(&e)) {
        printIndent(indent);
        std::cout << "Var(" << p->name << ")\n";
        return;
    }
    if (auto p = dynamic_cast<const BinaryExpr*>(&e)) {
        printIndent(indent);
        std::cout << "Binary(" << p->op << ")\n";
        printExpr(*p->lhs, indent + 1);
        printExpr(*p->rhs, indent + 1);
        return;
    }
    if (auto p = dynamic_cast<const CallExpr*>(&e)) {
        printIndent(indent);
        std::cout << "Call(" << p->callee << ")\n";
        for (auto& a : p->args) {
            printExpr(*a, indent + 1);
        }
        return;
    }

    printIndent(indent);
    std::cout << "<?> Unknown Expr\n";
}

void printProgram(const Program& prog) {
    std::cout << "Program\n";
    for (const auto& fn : prog.functions) {
        std::cout << "  Function(" << fn.name << ")\n";
        std::cout << "    Params:";
        for (auto& p : fn.params) std::cout << " " << p;
        std::cout << "\n";
        std::cout << "    Body:\n";
        printExpr(*fn.body, 3);
    }
}