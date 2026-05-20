#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Expr {
    virtual ~Expr() = default;
};

using ExprPtr = std::unique_ptr<Expr>;

struct IntExpr : Expr {
    long long value;
    explicit IntExpr(long long v) : value(v) {}
};

struct VarExpr : Expr {
    std::string name;
    explicit VarExpr(std::string n) : name(std::move(n)) {}
};

struct BinaryExpr : Expr {
    char op; // '+' or '*'
    ExprPtr lhs, rhs;
    BinaryExpr(char op_, ExprPtr l, ExprPtr r)
        : op(op_), lhs(std::move(l)), rhs(std::move(r)) {
    }
};

struct CallExpr : Expr {
    std::string callee;
    std::vector<ExprPtr> args;
    CallExpr(std::string c, std::vector<ExprPtr> a)
        : callee(std::move(c)), args(std::move(a)) {
    }
};

struct Function {
    std::string name;
    std::vector<std::string> params;
    ExprPtr body; // single expression for simplicity
};

struct Program {
    std::vector<Function> functions;
};
