#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <stdexcept>
#include <algorithm>

namespace semv2 {
    // ============================================================
    // 1) Types
    // ============================================================

    enum class TypeKind { Error, Int, Float, Char };

    static const char* typeName(TypeKind t) {
        switch (t) {
        case TypeKind::Error: return "error";
        case TypeKind::Int:   return "int";
        case TypeKind::Float: return "float";
        case TypeKind::Char:  return "char";
        }
        return "?";
    }

    static bool isNumeric(TypeKind t) {
        return t == TypeKind::Int || t == TypeKind::Float || t == TypeKind::Char;
    }

    // ����������� ������� ��������������:
    //   char -> int
    //   char -> float
    //   int  -> float
    // same type -> OK
    static bool canImplicitlyConvert(TypeKind from, TypeKind to) {
        if (from == TypeKind::Error || to == TypeKind::Error) return true;
        if (from == to) return true;

        if (from == TypeKind::Char && to == TypeKind::Int)   return true;
        if (from == TypeKind::Char && to == TypeKind::Float) return true;
        if (from == TypeKind::Int && to == TypeKind::Float) return true;

        return false;
    }

    // ��� ����������:
    // char + char -> int
    // int + char -> int
    // float + anything numeric -> float
    static TypeKind commonArithmeticType(TypeKind a, TypeKind b) {
        if (a == TypeKind::Error || b == TypeKind::Error) return TypeKind::Error;
        if (!isNumeric(a) || !isNumeric(b)) return TypeKind::Error;

        if (a == TypeKind::Float || b == TypeKind::Float) return TypeKind::Float;
        return TypeKind::Int;
    }

    // ============================================================
    // 2) AST
    // ============================================================

    struct Expr {
        TypeKind inferred = TypeKind::Error;
        virtual ~Expr() = default;
    };
    using ExprPtr = std::unique_ptr<Expr>;

    struct IntLit : Expr {
        long long v;
        explicit IntLit(long long x) : v(x) { inferred = TypeKind::Int; }
    };

    struct FloatLit : Expr {
        double v;
        explicit FloatLit(double x) : v(x) { inferred = TypeKind::Float; }
    };

    struct CharLit : Expr {
        char v;
        explicit CharLit(char x) : v(x) { inferred = TypeKind::Char; }
    };

    struct VarRef : Expr {
        std::string name;
        explicit VarRef(std::string n) : name(std::move(n)) {}
    };

    struct Binary : Expr {
        char op; // '+', '*'
        ExprPtr lhs;
        ExprPtr rhs;
        Binary(char o, ExprPtr a, ExprPtr b)
            : op(o), lhs(std::move(a)), rhs(std::move(b)) {
        }
    };

    struct Call : Expr {
        std::string callee;
        std::vector<ExprPtr> args;
        Call(std::string c, std::vector<ExprPtr> a)
            : callee(std::move(c)), args(std::move(a)) {
        }
    };

    struct Stmt {
        virtual ~Stmt() = default;
    };
    using StmtPtr = std::unique_ptr<Stmt>;

    struct VarDecl : Stmt {
        TypeKind type;
        std::string name;
        std::optional<ExprPtr> init;

        VarDecl(TypeKind t, std::string n, std::optional<ExprPtr> i = std::nullopt)
            : type(t), name(std::move(n)), init(std::move(i)) {
        }
    };

    struct Assign : Stmt {
        std::string name;
        ExprPtr value;
        Assign(std::string n, ExprPtr v)
            : name(std::move(n)), value(std::move(v)) {
        }
    };

    struct ExprStmt : Stmt {
        ExprPtr expr;
        explicit ExprStmt(ExprPtr e) : expr(std::move(e)) {}
    };

    struct Return : Stmt {
        ExprPtr expr;
        explicit Return(ExprPtr e) : expr(std::move(e)) {}
    };

    struct Block : Stmt {
        std::vector<StmtPtr> stmts;
    };

    struct Param {
        TypeKind type;
        std::string name;
    };

    struct Function {
        std::string name;
        TypeKind retType;
        std::vector<Param> params;
        std::unique_ptr<Block> body;
    };

    struct Program {
        std::vector<Function> functions;
    };

    // ============================================================
    // 3) Diagnostics
    // ============================================================

    struct Diagnostic {
        std::string msg;
    };

    struct Diagnostics {
        std::vector<Diagnostic> items;

        void error(std::string m) {
            items.push_back({ std::move(m) });
        }

        bool ok() const {
            return items.empty();
        }
    };

    // ============================================================
    // 4) Semantic Analyzer
    // ============================================================

    struct FnSig {
        TypeKind ret;
        std::vector<TypeKind> params;
        std::vector<std::string> paramNames;
    };

    struct VarInfo {
        TypeKind type;
        bool initialized;
    };

    class SemanticAnalyzer {
    public:
        Diagnostics analyze(Program& prog) {
            Diagnostics D;
            buildFunctionTable(prog, D);

            for (auto& fn : prog.functions) {
                analyzeFunction(fn, D);
            }

            return D;
        }

    private:
        std::unordered_map<std::string, FnSig> fns_;
        std::vector<std::unordered_map<std::string, VarInfo>> scopes_;

        void enterScope() {
            scopes_.push_back({});
        }

        void exitScope() {
            if (!scopes_.empty()) {
                scopes_.pop_back();
            }
        }

        VarInfo* lookupVar(const std::string& name) {
            for (int i = (int)scopes_.size() - 1; i >= 0; --i) {
                auto it = scopes_[i].find(name);
                if (it != scopes_[i].end()) {
                    return &it->second;
                }
            }
            return nullptr;
        }

        bool declareVarInCurrent(const std::string& name, VarInfo info, Diagnostics& D) {
            auto& cur = scopes_.back();
            if (cur.count(name)) {
                D.error("redeclared variable '" + name + "' in the same scope");
                return false;
            }
            cur.emplace(name, info);
            return true;
        }

        void buildFunctionTable(Program& prog, Diagnostics& D) {
            fns_.clear();

            for (auto& fn : prog.functions) {
                FnSig sig;
                sig.ret = fn.retType;
                for (auto& p : fn.params) {
                    sig.params.push_back(p.type);
                    sig.paramNames.push_back(p.name);
                }

                auto [it, inserted] = fns_.emplace(fn.name, sig);
                if (!inserted) {
                    D.error("duplicate function '" + fn.name + "'");
                }
            }
        }

        void analyzeFunction(Function& fn, Diagnostics& D) {
            std::unordered_set<std::string> seenParams;
            for (auto& p : fn.params) {
                if (!seenParams.insert(p.name).second) {
                    D.error("in function '" + fn.name + "': duplicate parameter '" + p.name + "'");
                }
            }

            scopes_.clear();
            enterScope(); // scope �������

            for (auto& p : fn.params) {
                declareVarInCurrent(p.name, VarInfo{ p.type, true }, D);
            }

            bool hasReturn = analyzeBlock(*fn.body, fn, D);
            if (!hasReturn) {
                D.error(
                    "in function '" + fn.name + "': missing return statement (function returns " +
                    std::string(typeName(fn.retType)) + ")"
                );
            }

            exitScope();
        }

        bool analyzeBlock(Block& b, Function& fn, Diagnostics& D) {
            enterScope();

            bool sawReturn = false;
            for (auto& st : b.stmts) {
                bool cur = analyzeStmt(*st, fn, D);
                sawReturn = sawReturn || cur;
            }

            exitScope();
            return sawReturn;
        }

        bool analyzeStmt(Stmt& st, Function& fn, Diagnostics& D) {
            if (auto* s = dynamic_cast<VarDecl*>(&st)) {
                bool declared = declareVarInCurrent(s->name, VarInfo{ s->type, false }, D);

                if (s->init.has_value() && s->init.value()) {
                    TypeKind initT = inferExpr(*s->init.value(), fn, D);
                    if (declared) {
                        if (!canImplicitlyConvert(initT, s->type)) {
                            D.error(
                                "cannot initialize variable '" + s->name +
                                "' of type " + std::string(typeName(s->type)) +
                                " with expression of type " + std::string(typeName(initT))
                            );
                        }
                        else {
                            VarInfo* vi = lookupVar(s->name);
                            if (vi) vi->initialized = true;
                        }
                    }
                }
                return false;
            }

            if (auto* s = dynamic_cast<Assign*>(&st)) {
                VarInfo* vi = lookupVar(s->name);
                if (!vi) {
                    D.error("assignment to undeclared variable '" + s->name + "'");
                    (void)inferExpr(*s->value, fn, D);
                    return false;
                }

                TypeKind rhsT = inferExpr(*s->value, fn, D);
                if (!canImplicitlyConvert(rhsT, vi->type)) {
                    D.error(
                        "cannot assign expression of type " + std::string(typeName(rhsT)) +
                        " to variable '" + s->name +
                        "' of type " + std::string(typeName(vi->type))
                    );
                }
                else {
                    vi->initialized = true;
                }
                return false;
            }

            if (auto* s = dynamic_cast<ExprStmt*>(&st)) {
                (void)inferExpr(*s->expr, fn, D);
                return false;
            }

            if (auto* s = dynamic_cast<Return*>(&st)) {
                TypeKind rt = inferExpr(*s->expr, fn, D);
                if (!canImplicitlyConvert(rt, fn.retType)) {
                    D.error(
                        "in function '" + fn.name + "': return type mismatch: returning " +
                        std::string(typeName(rt)) + " but function returns " +
                        std::string(typeName(fn.retType))
                    );
                }
                return true;
            }

            if (auto* s = dynamic_cast<Block*>(&st)) {
                return analyzeBlock(*s, fn, D);
            }

            D.error("in function '" + fn.name + "': unknown statement node");
            return false;
        }

        TypeKind inferExpr(Expr& e, Function& fn, Diagnostics& D) {
            if (dynamic_cast<IntLit*>(&e)) {
                e.inferred = TypeKind::Int;
                return e.inferred;
            }

            if (dynamic_cast<FloatLit*>(&e)) {
                e.inferred = TypeKind::Float;
                return e.inferred;
            }

            if (dynamic_cast<CharLit*>(&e)) {
                e.inferred = TypeKind::Char;
                return e.inferred;
            }

            if (auto* v = dynamic_cast<VarRef*>(&e)) {
                VarInfo* vi = lookupVar(v->name);
                if (!vi) {
                    D.error("in function '" + fn.name + "': use of undeclared variable '" + v->name + "'");
                    e.inferred = TypeKind::Error;
                    return e.inferred;
                }

                if (!vi->initialized) {
                    D.error("in function '" + fn.name + "': use of uninitialized variable '" + v->name + "'");
                }

                e.inferred = vi->type;
                return e.inferred;
            }

            if (auto* b = dynamic_cast<Binary*>(&e)) {
                TypeKind lt = inferExpr(*b->lhs, fn, D);
                TypeKind rt = inferExpr(*b->rhs, fn, D);

                if (!isNumeric(lt) || !isNumeric(rt)) {
                    D.error(
                        "in function '" + fn.name + "': binary operator '" + std::string(1, b->op) +
                        "' expects numeric operands, got " + std::string(typeName(lt)) +
                        " and " + std::string(typeName(rt))
                    );
                    e.inferred = TypeKind::Error;
                    return e.inferred;
                }

                e.inferred = commonArithmeticType(lt, rt);
                return e.inferred;
            }

            if (auto* c = dynamic_cast<Call*>(&e)) {
                auto it = fns_.find(c->callee);
                if (it == fns_.end()) {
                    D.error("in function '" + fn.name + "': call to undefined function '" + c->callee + "'");
                    for (auto& a : c->args) {
                        (void)inferExpr(*a, fn, D);
                    }
                    e.inferred = TypeKind::Error;
                    return e.inferred;
                }

                const FnSig& sig = it->second;

                if ((int)c->args.size() != (int)sig.params.size()) {
                    D.error(
                        "in function '" + fn.name + "': function '" + c->callee +
                        "' expects " + std::to_string(sig.params.size()) +
                        " args, got " + std::to_string(c->args.size())
                    );
                }

                int n = std::min((int)c->args.size(), (int)sig.params.size());
                for (int i = 0; i < n; ++i) {
                    TypeKind at = inferExpr(*c->args[i], fn, D);
                    TypeKind pt = sig.params[i];
                    if (!canImplicitlyConvert(at, pt)) {
                        D.error(
                            "in function '" + fn.name + "': arg #" + std::to_string(i + 1) +
                            " of call '" + c->callee + "' has type " +
                            std::string(typeName(at)) + ", cannot convert to " +
                            std::string(typeName(pt))
                        );
                    }
                }

                for (int i = n; i < (int)c->args.size(); ++i) {
                    (void)inferExpr(*c->args[i], fn, D);
                }

                e.inferred = sig.ret;
                return e.inferred;
            }

            D.error("in function '" + fn.name + "': unknown expression node");
            e.inferred = TypeKind::Error;
            return e.inferred;
        }
    };

    // ============================================================
    // 5) Builders
    // ============================================================

    static ExprPtr i(long long v) {
        return std::make_unique<IntLit>(v);
    }

    static ExprPtr f(double v) {
        return std::make_unique<FloatLit>(v);
    }

    static ExprPtr ch(char v) {
        return std::make_unique<CharLit>(v);
    }

    static ExprPtr var(std::string n) {
        return std::make_unique<VarRef>(std::move(n));
    }

    static ExprPtr add(ExprPtr a, ExprPtr b) {
        return std::make_unique<Binary>('+', std::move(a), std::move(b));
    }

    static ExprPtr mul(ExprPtr a, ExprPtr b) {
        return std::make_unique<Binary>('*', std::move(a), std::move(b));
    }

    template <typename... Ts>
    static std::vector<ExprPtr> exprs(Ts... xs) {
        std::vector<ExprPtr> v;
        v.reserve(sizeof...(xs));
        (v.push_back(std::move(xs)), ...);
        return v;
    }

    static ExprPtr call(std::string name, std::vector<ExprPtr> args) {
        return std::make_unique<Call>(std::move(name), std::move(args));
    }

    static StmtPtr decl(TypeKind t, std::string n, std::optional<ExprPtr> init = std::nullopt) {
        return std::make_unique<VarDecl>(t, std::move(n), std::move(init));
    }

    static StmtPtr asg(std::string n, ExprPtr e) {
        return std::make_unique<Assign>(std::move(n), std::move(e));
    }

    static StmtPtr ret(ExprPtr e) {
        return std::make_unique<Return>(std::move(e));
    }

    static StmtPtr estmt(ExprPtr e) {
        return std::make_unique<ExprStmt>(std::move(e));
    }

    template <typename... Ts>
    static std::vector<StmtPtr> stmts(Ts... xs) {
        std::vector<StmtPtr> v;
        v.reserve(sizeof...(xs));
        (v.push_back(std::move(xs)), ...);
        return v;
    }

    static std::unique_ptr<Block> block(std::vector<StmtPtr> ss) {
        auto b = std::make_unique<Block>();
        b->stmts = std::move(ss);
        return b;
    }

    static StmtPtr blockStmt(std::vector<StmtPtr> ss) {
        auto b = std::make_unique<Block>();
        b->stmts = std::move(ss);
        return b;
    }

    // ============================================================
    // 6) Hardcoded programs
    // ============================================================

    static Program buildPassProgram() {
        Program P;

        // float toFloat(int x) { float y = x; return y; }
        {
            Function fn;
            fn.name = "toFloat";
            fn.retType = TypeKind::Float;
            fn.params.push_back({ TypeKind::Int, "x" });
            fn.body = block(stmts(
                decl(TypeKind::Float, "y", ExprPtr(var("x"))),
                ret(var("y"))
            ));
            P.functions.push_back(std::move(fn));
        }

        // int sum(int a, int b) {
        //   int r = a + b;
        //   { int tmp = r; r = tmp + 1; }
        //   return r;
        // }
        {
            Function fn;
            fn.name = "sum";
            fn.retType = TypeKind::Int;
            fn.params.push_back({ TypeKind::Int, "a" });
            fn.params.push_back({ TypeKind::Int, "b" });
            fn.body = block(stmts(
                decl(TypeKind::Int, "r", add(var("a"), var("b"))),
                blockStmt(stmts(
                    decl(TypeKind::Int, "tmp", ExprPtr(var("r"))),
                    asg("r", add(var("tmp"), i(1)))
                )),
                ret(var("r"))
            ));
            P.functions.push_back(std::move(fn));
        }

        // int rec(int n) { return n + 1; }
        {
            Function fn;
            fn.name = "rec";
            fn.retType = TypeKind::Int;
            fn.params.push_back({ TypeKind::Int, "n" });
            fn.body = block(stmts(
                ret(add(var("n"), i(1)))
            ));
            P.functions.push_back(std::move(fn));
        }

        // int main() {
        //   int x = 3;
        //   float ff = toFloat(x);
        //   char c = 'A';
        //   int z = sum(x, c);
        //   { int x = 10; z = sum(x, 1); }
        //   return rec(z);
        // }
        {
            Function fn;
            fn.name = "main";
            fn.retType = TypeKind::Int;
            fn.body = block(stmts(
                decl(TypeKind::Int, "x", i(3)),
                decl(TypeKind::Float, "ff", call("toFloat", exprs(var("x")))),
                decl(TypeKind::Char, "c", ch('A')),
                decl(TypeKind::Int, "z", call("sum", exprs(var("x"), var("c")))),
                blockStmt(stmts(
                    decl(TypeKind::Int, "x", i(10)),
                    asg("z", call("sum", exprs(var("x"), i(1))))
                )),
                ret(call("rec", exprs(var("z"))))
            ));
            P.functions.push_back(std::move(fn));
        }

        return P;
    }

    static Program buildFailProgram() {
        Program P;

        // int baz(int p) { int x = p; return x; }
        {
            Function fn;
            fn.name = "baz";
            fn.retType = TypeKind::Int;
            fn.params.push_back({ TypeKind::Int, "p" });
            fn.body = block(stmts(
                decl(TypeKind::Int, "x", ExprPtr(var("p"))),
                ret(var("x"))
            ));
            P.functions.push_back(std::move(fn));
        }

        // duplicate baz
        {
            Function fn;
            fn.name = "baz";
            fn.retType = TypeKind::Int;
            fn.body = block(stmts(
                ret(i(0))
            ));
            P.functions.push_back(std::move(fn));
        }

        // float bar() { int a = 1; }  // missing return
        {
            Function fn;
            fn.name = "bar";
            fn.retType = TypeKind::Float;
            fn.body = block(stmts(
                decl(TypeKind::Int, "a", i(1))
            ));
            P.functions.push_back(std::move(fn));
        }

        // int foo(int a, float b) {
        //   int x;
        //   int x = 5;
        //   y = 1;
        //   int z = x + 1;
        //   char ch;
        //   ch = 300;
        //   { int inner = 2; }
        //   int k = inner;
        //   return b;
        // }
        {
            Function fn;
            fn.name = "foo";
            fn.retType = TypeKind::Int;
            fn.params.push_back({ TypeKind::Int, "a" });
            fn.params.push_back({ TypeKind::Float, "b" });
            fn.body = block(stmts(
                decl(TypeKind::Int, "x"),
                decl(TypeKind::Int, "x", i(5)),
                asg("y", i(1)),
                decl(TypeKind::Int, "z", add(var("x"), i(1))),
                decl(TypeKind::Char, "ch"),
                asg("ch", i(300)),
                blockStmt(stmts(
                    decl(TypeKind::Int, "inner", i(2))
                )),
                decl(TypeKind::Int, "k", ExprPtr(var("inner"))),
                ret(var("b"))
            ));
            P.functions.push_back(std::move(fn));
        }

        // int main() {
        //   int m = baz(1,2);
        //   float q = unknown(1);
        //   return 'x' + 1.5;
        // }
        {
            Function fn;
            fn.name = "main";
            fn.retType = TypeKind::Int;
            fn.body = block(stmts(
                decl(TypeKind::Int, "m", call("baz", exprs(i(1), i(2)))),
                decl(TypeKind::Float, "q", call("unknown", exprs(i(1)))),
                ret(add(ch('x'), f(1.5)))
            ));
            P.functions.push_back(std::move(fn));
        }

        return P;
    }

    // ============================================================
    // 7) Runner
    // ============================================================

    static void printDiagnostics(const Diagnostics& D) {
        for (const auto& d : D.items) {
            std::cout << "  error: " << d.msg << "\n";
        }
    }
}

void runSemantics2();
