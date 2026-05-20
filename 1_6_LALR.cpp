//#include <bits/stdc++.h>
//#include "1_5_Lexer.hpp"
#include "1_6_LALR.hpp"
//#include "1_5_ast.hpp"
//#include "1_5_tests.hpp"
//#include "1_6_LALR.hpp"

#include <set>
#include <deque>
#include <algorithm>
#include <cctype>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <iostream>

using namespace std;

// ============================================================
// 1) Lexer1616 (совместим с твоим старым)  :contentReference[oaicite:4]{index=4}
// ============================================================

enum class Tokkind16 {
    Fn, Ident, Int,
    LParen, RParen, LBrace, RBrace,
    Comma, Semi,
    Plus, Star,
    End
};

struct Token16 {
    Tokkind16 kind;
    std::string text;   // for Ident
    long long intValue; // for Int
};

static const char* tokName16(Tokkind16 k) {
    switch (k) {
    case Tokkind16::Fn: return "fn";
    case Tokkind16::Ident: return "IDENT";
    case Tokkind16::Int: return "INT";
    case Tokkind16::LParen: return "(";
    case Tokkind16::RParen: return ")";
    case Tokkind16::LBrace: return "{";
    case Tokkind16::RBrace: return "}";
    case Tokkind16::Comma: return ",";
    case Tokkind16::Semi: return ";";
    case Tokkind16::Plus: return "+";
    case Tokkind16::Star: return "*";
    case Tokkind16::End: return "EOF";
    }
    return "?";
}

class Lexer1616 {
public:
    explicit Lexer1616(std::string src) : s_(std::move(src)) {}

    std::vector<Token16> lexAll() {
        std::vector<Token16> out;
        while (true) {
            skipWs();
            if (i_ >= s_.size()) { out.push_back(tok(Tokkind16::End)); break; }

            char c = s_[i_];
            if (std::isalpha((unsigned char)c) || c == '_') {
                out.push_back(lexIdentOrKeyword());
            }
            else if (std::isdigit((unsigned char)c)) {
                out.push_back(lexInt());
            }
            else {
                switch (c) {
                case '(': out.push_back(tok1(Tokkind16::LParen)); break;
                case ')': out.push_back(tok1(Tokkind16::RParen)); break;
                case '{': out.push_back(tok1(Tokkind16::LBrace)); break;
                case '}': out.push_back(tok1(Tokkind16::RBrace)); break;
                case ',': out.push_back(tok1(Tokkind16::Comma)); break;
                case ';': out.push_back(tok1(Tokkind16::Semi)); break;
                case '+': out.push_back(tok1(Tokkind16::Plus)); break;
                case '*': out.push_back(tok1(Tokkind16::Star)); break;
                default:
                    throw std::runtime_error(std::string("Unexpected char: ") + c);
                }
            }
        }
        return out;
    }

private:
    std::string s_;
    size_t i_ = 0;

    void skipWs() {
        while (i_ < s_.size() && std::isspace((unsigned char)s_[i_])) i_++;
    }

    Token16 tok(Tokkind16 k) { return Token16{ k, "", 0 }; }

    Token16 tok1(Tokkind16 k) {
        i_++;
        return tok(k);
    }

    Token16 lexIdentOrKeyword() {
        size_t start = i_;
        while (i_ < s_.size()) {
            char c = s_[i_];
            if (std::isalnum((unsigned char)c) || c == '_') i_++;
            else break;
        }
        std::string t = s_.substr(start, i_ - start);
        if (t == "fn") return Token16{ Tokkind16::Fn, "", 0 };
        return Token16{ Tokkind16::Ident, t, 0 };
    }

    Token16 lexInt() {
        size_t start = i_;
        while (i_ < s_.size() && std::isdigit((unsigned char)s_[i_])) i_++;
        long long v = std::stoll(s_.substr(start, i_ - start));
        return Token16{ Tokkind16::Int, "", v };
    }
};

// ============================================================
// 2) AST + printer (совместим с твоим старым) :contentReference[oaicite:5]{index=5} :contentReference[oaicite:6]{index=6}
// ============================================================

struct Expr16 { virtual ~Expr16() = default; };
using Expr16Ptr = std::unique_ptr<Expr16>;

struct IntExpr16 : Expr16 {
    long long value;
    explicit IntExpr16(long long v) : value(v) {}
};

struct VarExpr16 : Expr16 {
    std::string name;
    explicit VarExpr16(std::string n) : name(std::move(n)) {}
};

struct BinaryExpr16 : Expr16 {
    char op; // '+' or '*'
    Expr16Ptr lhs, rhs;
    BinaryExpr16(char op_, Expr16Ptr l, Expr16Ptr r)
        : op(op_), lhs(std::move(l)), rhs(std::move(r)) {
    }
};

struct CallExpr16 : Expr16 {
    std::string callee;
    std::vector<Expr16Ptr> args;
    CallExpr16(std::string c, std::vector<Expr16Ptr> a)
        : callee(std::move(c)), args(std::move(a)) {
    }
};

struct Function16 {
    std::string name;
    std::vector<std::string> params;
    Expr16Ptr body; // single Expr16ession for simplicity
};

struct Program16 {
    std::vector<Function16> Function16s;
};

static void printIndent(int n) { for (int i = 0; i < n; ++i) std::cout << "  "; }

static void printExpr16(const Expr16& e, int indent) {
    if (auto p = dynamic_cast<const IntExpr16*>(&e)) {
        printIndent(indent);
        std::cout << "Int(" << p->value << ")\n";
        return;
    }
    if (auto p = dynamic_cast<const VarExpr16*>(&e)) {
        printIndent(indent);
        std::cout << "Var(" << p->name << ")\n";
        return;
    }
    if (auto p = dynamic_cast<const BinaryExpr16*>(&e)) {
        printIndent(indent);
        std::cout << "Binary(" << p->op << ")\n";
        printExpr16(*p->lhs, indent + 1);
        printExpr16(*p->rhs, indent + 1);
        return;
    }
    if (auto p = dynamic_cast<const CallExpr16*>(&e)) {
        printIndent(indent);
        std::cout << "Call(" << p->callee << ")\n";
        for (auto& a : p->args) printExpr16(*a, indent + 1);
        return;
    }

    printIndent(indent);
    std::cout << "<?> Unknown Expr16\n";
}

static void printProgram16(const Program16& prog) {
    std::cout << "Program16\n";
    for (const auto& fn : prog.Function16s) {
        std::cout << "  Function16(" << fn.name << ")\n";
        std::cout << "    Params:";
        for (auto& p : fn.params) std::cout << " " << p;
        std::cout << "\n";
        std::cout << "    Body:\n";
        printExpr16(*fn.body, 3);
    }
}

// ============================================================
// 3) Grammar / LALR(1) generator (LR(1) -> merge cores)
// ============================================================

enum class SymKind { T, N };

struct Sym {
    SymKind kind;
    int id; // terminal id or nonterminal id
    bool operator==(const Sym& o) const { return kind == o.kind && id == o.id; }
    bool operator<(const Sym& o) const { return kind < o.kind || (kind == o.kind && id < o.id); }
};

struct Prod {
    int lhsN;                 // nonterminal id
    std::vector<Sym> rhs;     // symbols
};

struct Grammar {
    // Terminals: map Tokkind16 -> terminal id
    // Nonterminals: 0..N-1
    vector<string> Tname;     // terminal names
    vector<string> Nname;     // nonterminal names
    vector<Prod> prods;       // productions (indexed)
    int startN = -1;          // S' nonterminal id
    int eofT = -1;          // EOF terminal id
};

static string symToString(const Grammar& G, const Sym& s) {
    if (s.kind == SymKind::T) return G.Tname[s.id];
    return G.Nname[s.id];
}

// ---------- FIRST sets (terminals only, epsilon tracked separately) ----------
struct FirstSet {
    std::unordered_set<int> terms; // terminal ids
    bool hasEps = false;
};

static FirstSet firstOfSeq(const Grammar& G,
    const vector<Sym>& seq,
    size_t startIdx,
    const vector<FirstSet>& firstN,
    int lookaheadT) {
    // FIRST(seq[startIdx..] + lookahead)
    FirstSet out;
    bool allEps = true;
    for (size_t i = startIdx; i < seq.size(); ++i) {
        const Sym& s = seq[i];
        if (s.kind == SymKind::T) {
            out.terms.insert(s.id);
            allEps = false;
            return out;
        }
        else {
            const FirstSet& fs = firstN[s.id];
            for (int t : fs.terms) out.terms.insert(t);
            if (!fs.hasEps) { allEps = false; return out; }
        }
    }
    if (allEps) {
        out.terms.insert(lookaheadT);
    }
    return out;
}

static vector<FirstSet> computeFirstN(const Grammar& G) {
    vector<FirstSet> firstN(G.Nname.size());

    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& p : G.prods) {
            FirstSet accum;
            bool allEps = true;

            for (const auto& s : p.rhs) {
                if (s.kind == SymKind::T) {
                    if (!firstN[p.lhsN].terms.count(s.id)) {
                        firstN[p.lhsN].terms.insert(s.id);
                        changed = true;
                    }
                    allEps = false;
                    break;
                }
                else {
                    // add FIRST(nonterm) minus eps
                    for (int t : firstN[s.id].terms) {
                        if (!firstN[p.lhsN].terms.count(t)) {
                            firstN[p.lhsN].terms.insert(t);
                            changed = true;
                        }
                    }
                    if (!firstN[s.id].hasEps) { allEps = false; break; }
                }
            }

            if (allEps) {
                if (!firstN[p.lhsN].hasEps) { firstN[p.lhsN].hasEps = true; changed = true; }
            }
        }
    }
    return firstN;
}

// ---------- LR(1) items ----------
struct LR1Item {
    int prodId;
    int dot;       // 0..rhs.size
    int laT;       // lookahead terminal id
};

static bool operator==(const LR1Item& a, const LR1Item& b) {
    return a.prodId == b.prodId && a.dot == b.dot && a.laT == b.laT;
}

struct LR1ItemHash {
    size_t operator()(const LR1Item& it) const noexcept {
        return ((size_t)it.prodId * 1315423911u) ^ ((size_t)it.dot * 2654435761u) ^ (size_t)it.laT;
    }
};

struct ItemSet {
    // Use unordered_set for closure operations, then canonicalize to sorted vector for keys
    std::unordered_set<LR1Item, LR1ItemHash> items;
};

static vector<LR1Item> canonicalVec(const ItemSet& S) {
    vector<LR1Item> v(S.items.begin(), S.items.end());
    sort(v.begin(), v.end(), [](auto& a, auto& b) {
        if (a.prodId != b.prodId) return a.prodId < b.prodId;
        if (a.dot != b.dot)    return a.dot < b.dot;
        return a.laT < b.laT;
        });
    return v;
}

static string keyOf(const vector<LR1Item>& v) {
    // stable key for map
    string k;
    k.reserve(v.size() * 12);
    for (auto& it : v) {
        k += to_string(it.prodId) + ":" + to_string(it.dot) + ":" + to_string(it.laT) + ";";
    }
    return k;
}

// core key (LR(0) kernel) for merging
static string coreKeyOf(const vector<LR1Item>& v) {
    vector<pair<int, int>> core;
    core.reserve(v.size());
    for (auto& it : v) core.push_back({ it.prodId, it.dot });
    sort(core.begin(), core.end());
    core.erase(unique(core.begin(), core.end()), core.end());
    string k;
    k.reserve(core.size() * 10);
    for (auto& p : core) k += to_string(p.first) + ":" + to_string(p.second) + ";";
    return k;
}

static ItemSet closureLR1(const Grammar& G, const vector<FirstSet>& firstN, ItemSet I) {
    bool changed = true;
    while (changed) {
        changed = false;
        vector<LR1Item> cur(I.items.begin(), I.items.end());
        for (auto& it : cur) {
            const Prod& p = G.prods[it.prodId];
            if (it.dot >= (int)p.rhs.size()) continue;
            Sym B = p.rhs[it.dot];
            if (B.kind != SymKind::N) continue;

            // lookaheads for productions of B: FIRST(beta + la)
            FirstSet laSet = firstOfSeq(G, p.rhs, it.dot + 1, firstN, it.laT);

            for (int prod2 = 0; prod2 < (int)G.prods.size(); ++prod2) {
                if (G.prods[prod2].lhsN != B.id) continue;
                for (int t : laSet.terms) {
                    LR1Item ni{ prod2, 0, t };
                    if (!I.items.count(ni)) {
                        I.items.insert(ni);
                        changed = true;
                    }
                }
            }
        }
    }
    return I;
}

static ItemSet gotoLR1(const Grammar& G, const vector<FirstSet>& firstN, const ItemSet& I, const Sym& X) {
    ItemSet J;
    for (auto& it : I.items) {
        const Prod& p = G.prods[it.prodId];
        if (it.dot >= (int)p.rhs.size()) continue;
        if (!(p.rhs[it.dot] == X)) continue;
        J.items.insert(LR1Item{ it.prodId, it.dot + 1, it.laT });
    }
    if (J.items.empty()) return J;
    return closureLR1(G, firstN, std::move(J));
}

struct LR1Automaton {
    vector<ItemSet> states;
    vector<map<Sym, int>> trans; // per-state transitions
};

static LR1Automaton buildCanonicalLR1(const Grammar& G) {
    auto firstN = computeFirstN(G);

    LR1Automaton A;

    // initial item: S' -> • Program16, EOF
    // We assume production 0 is S' -> Program16
    ItemSet I0;
    I0.items.insert(LR1Item{ 0, 0, G.eofT });
    I0 = closureLR1(G, firstN, std::move(I0));

    unordered_map<string, int> idOf;
    auto v0 = canonicalVec(I0);
    idOf[keyOf(v0)] = 0;

    A.states.push_back(std::move(I0));
    A.trans.push_back({});

    deque<int> q;
    q.push_back(0);

    // collect all symbols that can appear on transitions
    vector<Sym> allSyms;
    for (int t = 0; t < (int)G.Tname.size(); ++t) allSyms.push_back(Sym{ SymKind::T,t });
    for (int n = 0; n < (int)G.Nname.size(); ++n) allSyms.push_back(Sym{ SymKind::N,n });

    while (!q.empty()) {
        int i = q.front(); q.pop_front();
        for (auto& X : allSyms) {
            ItemSet J = gotoLR1(G, firstN, A.states[i], X);
            if (J.items.empty()) continue;
            auto vj = canonicalVec(J);
            string kj = keyOf(vj);
            int jId;
            auto it = idOf.find(kj);
            if (it == idOf.end()) {
                jId = (int)A.states.size();
                idOf[kj] = jId;
                A.states.push_back(std::move(J));
                A.trans.push_back({});
                q.push_back(jId);
            }
            else {
                jId = it->second;
            }
            A.trans[i][X] = jId;
        }
    }

    return A;
}

// ---------- Merge LR(1) -> LALR(1) by core ----------
struct LALRState {
    // core -> set of lookaheads
    // represent as map<pair<prod,dot>, set<la>>
    map<pair<int, int>, set<int>> coreToLA;
};

struct LALRAutomaton {
    vector<LALRState> states;
    vector<map<Sym, int>> trans;
    vector<int> lr1_to_lalr; // mapping
};

static LALRAutomaton mergeToLALR(const Grammar& G, const LR1Automaton& LR1) {
    LALRAutomaton L;
    int S = (int)LR1.states.size();
    vector<vector<LR1Item>> canon(S);

    unordered_map<string, int> coreId;
    L.lr1_to_lalr.resize(S, -1);

    // 1) assign merged state ids by core
    for (int i = 0; i < S; ++i) {
        canon[i] = canonicalVec(LR1.states[i]);
        string ck = coreKeyOf(canon[i]);
        auto it = coreId.find(ck);
        if (it == coreId.end()) {
            int nid = (int)L.states.size();
            coreId[ck] = nid;
            L.states.push_back(LALRState{});
            L.trans.push_back({});
            L.lr1_to_lalr[i] = nid;
        }
        else {
            L.lr1_to_lalr[i] = it->second;
        }
    }

    // 2) union lookaheads into merged states
    for (int i = 0; i < S; ++i) {
        int mi = L.lr1_to_lalr[i];
        for (auto& it : canon[i]) {
            L.states[mi].coreToLA[{it.prodId, it.dot}].insert(it.laT);
        }
    }

    // 3) merge transitions (must be consistent by core)
    for (int i = 0; i < S; ++i) {
        int mi = L.lr1_to_lalr[i];
        for (auto& [X, j] : LR1.trans[i]) {
            int mj = L.lr1_to_lalr[j];
            auto it = L.trans[mi].find(X);
            if (it == L.trans[mi].end()) {
                L.trans[mi][X] = mj;
            }
            else {
                // sanity: ensure same target
                if (it->second != mj) {
                    throw runtime_error("LALR merge inconsistency: same merged state has conflicting transition");
                }
            }
        }
    }

    return L;
}

// ---------- ACTION / GOTO table ----------
enum class ActKind { Error, Shift, Reduce, Accept };

struct Action {
    ActKind kind = ActKind::Error;
    int target = -1; // state for Shift, prodId for Reduce
};

static string actToString(const Action& a) {
    switch (a.kind) {
    case ActKind::Error:  return "err";
    case ActKind::Shift:  return "s" + to_string(a.target);
    case ActKind::Reduce: return "r" + to_string(a.target);
    case ActKind::Accept: return "acc";
    }
    return "?";
}

struct ParseTable {
    vector<vector<Action>> ACTION; // [state][terminal]
    vector<vector<int>>    GOTO;   // [state][nonterminal] -> state or -1
};

static ParseTable buildParseTable(const Grammar& G, const LALRAutomaton& A) {
    int nStates = (int)A.states.size();
    ParseTable T;
    T.ACTION.assign(nStates, vector<Action>(G.Tname.size(), Action{}));
    T.GOTO.assign(nStates, vector<int>(G.Nname.size(), -1));

    auto setAction = [&](int st, int term, Action a) {
        Action& cur = T.ACTION[st][term];
        if (cur.kind == ActKind::Error) { cur = a; return; }
        // conflict
        if (cur.kind != a.kind || cur.target != a.target) {
            cerr << "CONFLICT in ACTION[" << st << "," << G.Tname[term] << "]: "
                << actToString(cur) << " vs " << actToString(a) << "\n";
            throw runtime_error("Parse table conflict (grammar may be ambiguous for LALR)");
        }
        };

    for (int st = 0; st < nStates; ++st) {
        // transitions define shifts and gotos
        for (auto& [X, to] : A.trans[st]) {
            if (X.kind == SymKind::T) {
                setAction(st, X.id, Action{ ActKind::Shift, to });
            }
            else {
                T.GOTO[st][X.id] = to;
            }
        }

        // reductions/accept from items
        for (auto& [core, laSet] : A.states[st].coreToLA) {
            int prodId = core.first;
            int dot = core.second;
            const Prod& p = G.prods[prodId];
            if (dot != (int)p.rhs.size()) continue; // not complete

            for (int la : laSet) {
                if (p.lhsN == G.startN && la == G.eofT) {
                    setAction(st, la, Action{ ActKind::Accept, -1 });
                }
                else {
                    setAction(st, la, Action{ ActKind::Reduce, prodId });
                }
            }
        }
    }

    return T;
}

// ============================================================
// 4) Semantic values + Parser with shift/reduce
// ============================================================

struct Val {
    // terminal payload
    std::string s;
    long long i = 0;

    // nonterminal payload
    Expr16Ptr Expr16;
    vector<Expr16Ptr> Expr16List;
    vector<string> strList;
    vector<Function16> fnList;
    Function16 fn;
    Program16 prog;

    enum class Kind {
        None,
        Ident, Int,
        Expr16, Expr16List, StrList, FnList, Function16, Program16
    } kind = Kind::None;

    static Val none() { return Val{}; }

    static Val ident(string x) { Val v; v.kind = Kind::Ident; v.s = std::move(x); return v; }
    static Val integer(long long x) { Val v; v.kind = Kind::Int; v.i = x; return v; }

    static Val makeExpr16(Expr16Ptr e) { Val v; v.kind = Kind::Expr16; v.Expr16 = std::move(e); return v; }
    static Val makeExpr16List(vector<Expr16Ptr> a) { Val v; v.kind = Kind::Expr16List; v.Expr16List = std::move(a); return v; }
    static Val makeStrList(vector<string> a) { Val v; v.kind = Kind::StrList; v.strList = std::move(a); return v; }
    static Val makeFnList(vector<Function16> a) { Val v; v.kind = Kind::FnList; v.fnList = std::move(a); return v; }
    static Val makeFunction16(Function16 f) { Val v; v.kind = Kind::Function16; v.fn = std::move(f); return v; }
    static Val makeProgram16(Program16 p) { Val v; v.kind = Kind::Program16; v.prog = std::move(p); return v; }
};

// move helpers (because Expr16Ptr is move-only)
static vector<Expr16Ptr> moveExpr16List(vector<Expr16Ptr>& v) { return std::move(v); }

// ---------- Build the specific grammar ----------
struct Lang {
    Grammar G;
    // terminal ids
    int tFn, tIdent, tInt, tLParen, tRParen, tLBrace, tRBrace, tComma, tSemi, tPlus, tStar, tEOF;
    // nonterminal ids
    int nS0, nProgram16, nFunction16List, nFunction16, nParamOpt, nParamList, nParamListTail,
        nExpr16, nExpr16Tail, nTerm, nTermTail, nFactor, nFactorCallOpt, nArgOpt, nArgList, nArgListTail;
};

static Lang buildLang() {
    Lang L;
    auto& G = L.G;

    // terminals
    auto addT = [&](string name) { int id = (int)G.Tname.size(); G.Tname.push_back(std::move(name)); return id; };
    L.tFn = addT("fn");
    L.tIdent = addT("IDENT");
    L.tInt = addT("INT");
    L.tLParen = addT("(");
    L.tRParen = addT(")");
    L.tLBrace = addT("{");
    L.tRBrace = addT("}");
    L.tComma = addT(",");
    L.tSemi = addT(";");
    L.tPlus = addT("+");
    L.tStar = addT("*");
    L.tEOF = addT("EOF");
    G.eofT = L.tEOF;

    // nonterminals
    auto addN = [&](string name) { int id = (int)G.Nname.size(); G.Nname.push_back(std::move(name)); return id; };
    L.nS0 = addN("S'");
    L.nProgram16 = addN("Program16");
    L.nFunction16List = addN("Function16List");
    L.nFunction16 = addN("Function16");
    L.nParamOpt = addN("ParamOpt");
    L.nParamList = addN("ParamList");
    L.nParamListTail = addN("ParamListTail");
    L.nExpr16 = addN("Expr16");
    L.nExpr16Tail = addN("Expr16Tail");
    L.nTerm = addN("Term");
    L.nTermTail = addN("TermTail");
    L.nFactor = addN("Factor");
    L.nFactorCallOpt = addN("FactorCallOpt");
    L.nArgOpt = addN("ArgOpt");
    L.nArgList = addN("ArgList");
    L.nArgListTail = addN("ArgListTail");

    G.startN = L.nS0;

    auto T = [&](int tid) { return Sym{ SymKind::T, tid }; };
    auto N = [&](int nid) { return Sym{ SymKind::N, nid }; };

    auto addP = [&](int lhs, vector<Sym> rhs) {
        int id = (int)G.prods.size();
        G.prods.push_back(Prod{ lhs, std::move(rhs) });
        return id;
        };

    // Production list (IMPORTANT: keep stable indexes for semantic actions!)
    // 0: S' -> Program16
    addP(L.nS0, { N(L.nProgram16) });

    // Program16 -> Function16List EOF
    addP(L.nProgram16, { N(L.nFunction16List), T(L.tEOF) });

    // Function16List -> Function16 Function16List | ε
    addP(L.nFunction16List, { N(L.nFunction16), N(L.nFunction16List) });
    addP(L.nFunction16List, { /* eps */ });

    // Function16 -> fn IDENT ( ParamOpt ) { Expr16 ; }
    addP(L.nFunction16, { T(L.tFn), T(L.tIdent), T(L.tLParen), N(L.nParamOpt), T(L.tRParen),
                        T(L.tLBrace), N(L.nExpr16), T(L.tSemi), T(L.tRBrace) });

    // ParamOpt -> ParamList | ε
    addP(L.nParamOpt, { N(L.nParamList) });
    addP(L.nParamOpt, { /* eps */ });

    // ParamList -> IDENT ParamListTail
    addP(L.nParamList, { T(L.tIdent), N(L.nParamListTail) });

    // ParamListTail -> , IDENT ParamListTail | ε
    addP(L.nParamListTail, { T(L.tComma), T(L.tIdent), N(L.nParamListTail) });
    addP(L.nParamListTail, { /* eps */ });

    // Expr16 -> Term Expr16Tail
    addP(L.nExpr16, { N(L.nTerm), N(L.nExpr16Tail) });

    // Expr16Tail -> + Term Expr16Tail | ε
    addP(L.nExpr16Tail, { T(L.tPlus), N(L.nTerm), N(L.nExpr16Tail) });
    addP(L.nExpr16Tail, { /* eps */ });

    // Term -> Factor TermTail
    addP(L.nTerm, { N(L.nFactor), N(L.nTermTail) });

    // TermTail -> * Factor TermTail | ε
    addP(L.nTermTail, { T(L.tStar), N(L.nFactor), N(L.nTermTail) });
    addP(L.nTermTail, { /* eps */ });

    // Factor -> INT
    addP(L.nFactor, { T(L.tInt) });

    // Factor -> IDENT FactorCallOpt
    addP(L.nFactor, { T(L.tIdent), N(L.nFactorCallOpt) });

    // FactorCallOpt -> ( ArgOpt ) | ε
    addP(L.nFactorCallOpt, { T(L.tLParen), N(L.nArgOpt), T(L.tRParen) });
    addP(L.nFactorCallOpt, { /* eps */ });

    // ArgOpt -> ArgList | ε
    addP(L.nArgOpt, { N(L.nArgList) });
    addP(L.nArgOpt, { /* eps */ });

    // ArgList -> Expr16 ArgListTail
    addP(L.nArgList, { N(L.nExpr16), N(L.nArgListTail) });

    // ArgListTail -> , Expr16 ArgListTail | ε
    addP(L.nArgListTail, { T(L.tComma), N(L.nExpr16), N(L.nArgListTail) });
    addP(L.nArgListTail, { /* eps */ });

    // Factor -> ( Expr16 )
    addP(L.nFactor, { T(L.tLParen), N(L.nExpr16), T(L.tRParen) });

    return L;
}

static int termIdFromTok(const Lang& L, Tokkind16 k) {
    switch (k) {
    case Tokkind16::Fn: return L.tFn;
    case Tokkind16::Ident: return L.tIdent;
    case Tokkind16::Int: return L.tInt;
    case Tokkind16::LParen: return L.tLParen;
    case Tokkind16::RParen: return L.tRParen;
    case Tokkind16::LBrace: return L.tLBrace;
    case Tokkind16::RBrace: return L.tRBrace;
    case Tokkind16::Comma: return L.tComma;
    case Tokkind16::Semi: return L.tSemi;
    case Tokkind16::Plus: return L.tPlus;
    case Tokkind16::Star: return L.tStar;
    case Tokkind16::End: return L.tEOF;
    }
    return -1;
}

// ---------- Debug dump ----------
static void dumpState(const Grammar& G, const LALRAutomaton& A, int st) {
    cerr << "== LALR state " << st << " ==\n";
    for (auto& [core, la] : A.states[st].coreToLA) {
        int prodId = core.first;
        int dot = core.second;
        auto& p = G.prods[prodId];

        cerr << "  " << G.Nname[p.lhsN] << " -> ";
        for (int i = 0; i < (int)p.rhs.size(); ++i) {
            if (i == dot) cerr << "• ";
            cerr << symToString(G, p.rhs[i]) << " ";
        }
        if (dot == (int)p.rhs.size()) cerr << "• ";
        cerr << ", {";
        bool first = true;
        for (int t : la) { if (!first) cerr << ","; first = false; cerr << G.Tname[t]; }
        cerr << "}\n";
    }
    cerr << "  transitions:\n";
    for (auto& [X, to] : A.trans[st]) cerr << "    " << symToString(G, X) << " -> " << to << "\n";
}

class Parser {
public:
    Parser(vector<Token16> toks, bool debug = false)
        : toks_(std::move(toks)), debug_(debug) {
        L_ = buildLang();

        // Build LALR tables once per Parser instance (for education / debugging)
        auto lr1 = buildCanonicalLR1(L_.G);
        A_ = mergeToLALR(L_.G, lr1);
        T_ = buildParseTable(L_.G, A_);
    }

    Program16 parseProgram16() {
        // stack of (state, value)
        vector<int>  st;
        vector<Val>  val;

        st.push_back(0);
        val.push_back(Val::none());

        size_t ip = 0;
        while (true) {
            int s = st.back();
            Token16 look = (ip < toks_.size())
                ? toks_[ip]
                : Token16{ Tokkind16::End, "", 0 };
            int a = termIdFromTok(L_, look.kind);

            Action act = T_.ACTION[s][a];

            if (debug_) {
                cerr << "\n[PARSE] state=" << s << " lookahead=" << tokName16(look.kind);
                if (look.kind == Tokkind16::Ident) cerr << "(" << look.text << ")";
                if (look.kind == Tokkind16::Int)   cerr << "(" << look.intValue << ")";
                cerr << " action=" << actToString(act) << "\n";
            }

            if (act.kind == ActKind::Shift) {
                shift(st, val, look, act.target);
                ip++;
            }
            else if (act.kind == ActKind::Reduce) {
                reduce(st, val, act.target);
            }
            else if (act.kind == ActKind::Accept) {
                // after accept, Program16 should be on val stack
                // stack: [ ..., Program16, ...]
                for (int i = (int)val.size() - 1; i >= 0; --i) {
                    if (val[i].kind == Val::Kind::Program16) return std::move(val[i].prog);
                }
                throw runtime_error("ACCEPT but no Program16 value on stack");
            }
            else {
                // error: dump useful state info
                cerr << "\nParse error at Token16: " << tokName16(look.kind);
                if (look.kind == Tokkind16::Ident) cerr << "(" << look.text << ")";
                if (look.kind == Tokkind16::Int) cerr << "(" << look.intValue << ")";
                cerr << "\n";
                if (debug_) dumpState(L_.G, A_, s);

                // show expected terminals
                cerr << "Expected one of: ";
                bool first = true;
                for (int t = 0; t < (int)L_.G.Tname.size(); ++t) {
                    if (T_.ACTION[s][t].kind != ActKind::Error) {
                        if (!first) cerr << ", ";
                        first = false;
                        cerr << L_.G.Tname[t];
                    }
                }
                cerr << "\n";
                throw runtime_error("parse error");
            }
        }
    }

private:
    vector<Token16> toks_;
    bool debug_ = false;

    Lang L_;
    LALRAutomaton A_;
    ParseTable T_;

    // REQUIRED BY USER: key Function16s named shift/reduce
    void shift(vector<int>& st, vector<Val>& val, const Token16& tok, int toState) {
        if (debug_) cerr << "  shift -> " << toState << "\n";
        st.push_back(toState);

        // push semantic value for terminals
        if (tok.kind == Tokkind16::Ident) val.push_back(Val::ident(tok.text));
        else if (tok.kind == Tokkind16::Int) val.push_back(Val::integer(tok.intValue));
        else val.push_back(Val::none());
    }

    void reduce(vector<int>& st, vector<Val>& val, int prodId) {
        const Prod& p = L_.G.prods[prodId];
        int rhsLen = (int)p.rhs.size();

        if (debug_) {
            cerr << "  reduce r" << prodId << ": " << L_.G.Nname[p.lhsN] << " -> ";
            for (auto& s : p.rhs) cerr << symToString(L_.G, s) << " ";
            if (rhsLen == 0) cerr << "/*eps*/";
            cerr << "\n";
        }

        // pop rhs
        vector<Val> rhsVals;
        rhsVals.reserve(rhsLen);
        for (int i = 0; i < rhsLen; ++i) {
            st.pop_back();
            rhsVals.push_back(std::move(val.back()));
            val.pop_back();
        }
        reverse(rhsVals.begin(), rhsVals.end());

        // semantic action: build lhs value
        Val out = doReduce(prodId, rhsVals);

        // goto
        int s = st.back();
        int ns = T_.GOTO[s][p.lhsN];
        if (ns < 0) {
            if (debug_) dumpState(L_.G, A_, s);
            throw runtime_error("GOTO missing after reduce");
        }
        st.push_back(ns);
        val.push_back(std::move(out));
    }

    Val doReduce(int prodId, vector<Val>& r) {
        // Production IDs must match buildLang() order
        // 0: S' -> Program16
        // 1: Program16 -> Function16List EOF
        // 2: Function16List -> Function16 Function16List
        // 3: Function16List -> eps
        // 4: Function16 -> fn IDENT ( ParamOpt ) { Expr16 ; }
        // 5: ParamOpt -> ParamList
        // 6: ParamOpt -> eps
        // 7: ParamList -> IDENT ParamListTail
        // 8: ParamListTail -> , IDENT ParamListTail
        // 9: ParamListTail -> eps
        // 10: Expr16 -> Term Expr16Tail
        // 11: Expr16Tail -> + Term Expr16Tail
        // 12: Expr16Tail -> eps
        // 13: Term -> Factor TermTail
        // 14: TermTail -> * Factor TermTail
        // 15: TermTail -> eps
        // 16: Factor -> INT
        // 17: Factor -> IDENT FactorCallOpt
        // 18: FactorCallOpt -> ( ArgOpt )
        // 19: FactorCallOpt -> eps
        // 20: ArgOpt -> ArgList
        // 21: ArgOpt -> eps
        // 22: ArgList -> Expr16 ArgListTail
        // 23: ArgListTail -> , Expr16 ArgListTail
        // 24: ArgListTail -> eps
        // 25: Factor -> ( Expr16 )

        switch (prodId) {
        case 0: { // S' -> Program16
            // pass through
            return Val::makeProgram16(std::move(r[0].prog));
        }
        case 1: { // Program16 -> Function16List EOF
            Program16 p;
            p.Function16s = std::move(r[0].fnList);
            return Val::makeProgram16(std::move(p));
        }
        case 2: { // Function16List -> Function16 Function16List
            auto tail = std::move(r[1].fnList);
            tail.insert(tail.begin(), std::move(r[0].fn));
            return Val::makeFnList(std::move(tail));
        }
        case 3: { // Function16List -> eps
            return Val::makeFnList({});
        }
        case 4: { // Function16 -> fn IDENT ( ParamOpt ) { Expr16 ; }
            Function16 f;
            // r[1] is IDENT
            f.name = std::move(r[1].s);
            f.params = std::move(r[3].strList);
            f.body = std::move(r[6].Expr16);
            return Val::makeFunction16(std::move(f));
        }
        case 5: { // ParamOpt -> ParamList
            return Val::makeStrList(std::move(r[0].strList));
        }
        case 6: { // ParamOpt -> eps
            return Val::makeStrList({});
        }
        case 7: { // ParamList -> IDENT ParamListTail
            vector<string> v;
            v.push_back(std::move(r[0].s));
            auto tail = std::move(r[1].strList);
            v.insert(v.end(), std::make_move_iterator(tail.begin()), std::make_move_iterator(tail.end()));
            return Val::makeStrList(std::move(v));
        }
        case 8: { // ParamListTail -> , IDENT ParamListTail
            vector<string> v;
            v.push_back(std::move(r[1].s));
            auto tail = std::move(r[2].strList);
            v.insert(v.end(), std::make_move_iterator(tail.begin()), std::make_move_iterator(tail.end()));
            return Val::makeStrList(std::move(v));
        }
        case 9: { // ParamListTail -> eps
            return Val::makeStrList({});
        }
        case 10: { // Expr16 -> Term Expr16Tail
            // Expr16Tail returns list of Terms to add (right-recursive). fold left: (((t0 + t1) + t2) ...)
            Expr16Ptr e = std::move(r[0].Expr16);
            for (auto& t : r[1].Expr16List) {
                e = std::make_unique<BinaryExpr16>('+', std::move(e), std::move(t));
            }
            return Val::makeExpr16(std::move(e));
        }
        case 11: { // Expr16Tail -> + Term Expr16Tail
            vector<Expr16Ptr> v;
            v.push_back(std::move(r[1].Expr16));
            auto tail = std::move(r[2].Expr16List);
            // preserve order: [term] + tail
            v.insert(v.end(), std::make_move_iterator(tail.begin()), std::make_move_iterator(tail.end()));
            return Val::makeExpr16List(std::move(v));
        }
        case 12: { // Expr16Tail -> eps
            return Val::makeExpr16List({});
        }
        case 13: { // Term -> Factor TermTail
            Expr16Ptr e = std::move(r[0].Expr16);
            for (auto& f : r[1].Expr16List) {
                e = std::make_unique<BinaryExpr16>('*', std::move(e), std::move(f));
            }
            return Val::makeExpr16(std::move(e));
        }
        case 14: { // TermTail -> * Factor TermTail
            vector<Expr16Ptr> v;
            v.push_back(std::move(r[1].Expr16));
            auto tail = std::move(r[2].Expr16List);
            v.insert(v.end(), std::make_move_iterator(tail.begin()), std::make_move_iterator(tail.end()));
            return Val::makeExpr16List(std::move(v));
        }
        case 15: { // TermTail -> eps
            return Val::makeExpr16List({});
        }
        case 16: { // Factor -> INT
            return Val::makeExpr16(std::make_unique<IntExpr16>(r[0].i));
        }
        case 17: { // Factor -> IDENT FactorCallOpt
            // FactorCallOpt: either eps (no args marker) or a list args (we encode as Expr16List)
            if (r[1].kind == Val::Kind::Expr16List) {
                // call
                return Val::makeExpr16(std::make_unique<CallExpr16>(std::move(r[0].s), std::move(r[1].Expr16List)));
            }
            else {
                // variable
                return Val::makeExpr16(std::make_unique<VarExpr16>(std::move(r[0].s)));
            }
        }
        case 18: { // FactorCallOpt -> ( ArgOpt )
            // ArgOpt returns Expr16List (args)
            return Val::makeExpr16List(std::move(r[1].Expr16List));
        }
        case 19: { // FactorCallOpt -> eps
            // mark as "not a call" by using None
            return Val::none();
        }
        case 20: { // ArgOpt -> ArgList
            return Val::makeExpr16List(std::move(r[0].Expr16List));
        }
        case 21: { // ArgOpt -> eps
            return Val::makeExpr16List({});
        }
        case 22: { // ArgList -> Expr16 ArgListTail
            vector<Expr16Ptr> v;
            v.push_back(std::move(r[0].Expr16));
            auto tail = std::move(r[1].Expr16List);
            v.insert(v.end(), std::make_move_iterator(tail.begin()), std::make_move_iterator(tail.end()));
            return Val::makeExpr16List(std::move(v));
        }
        case 23: { // ArgListTail -> , Expr16 ArgListTail
            vector<Expr16Ptr> v;
            v.push_back(std::move(r[1].Expr16));
            auto tail = std::move(r[2].Expr16List);
            v.insert(v.end(), std::make_move_iterator(tail.begin()), std::make_move_iterator(tail.end()));
            return Val::makeExpr16List(std::move(v));
        }
        case 24: { // ArgListTail -> eps
            return Val::makeExpr16List({});
        }
        case 25: { // Factor -> ( Expr16 )
            return Val::makeExpr16(std::move(r[1].Expr16));
        }
        }

        throw runtime_error("Unknown production id in semantic action");
    }
};

// ============================================================
// 5) tests16 (те же примеры)  :contentReference[oaicite:7]{index=7}
// ============================================================

struct Test {
    std::string name;
    std::string src;
};

int runParseLALR(bool debug) {
    std::vector<Test> tests16 = {
        { "t1: precedence",        R"(fn main(){ 1 + 2 * 3; })" },
        { "t2: parentheses",       R"(fn main(){ (1 + 2) * 3; })" },
        { "t3: params + vars",     R"(fn addMul(x,y){ x + y * 2; })" },
        { "t4: call",              R"(fn f(x){ x * 2; } fn main(){ f(1 + 2*3); })" },
        { "t5: multiple args call",R"(fn g(a,b){ a + b; } fn main(){ g(10, 20*3); })" }
    };

    for (auto& t : tests16) {
        try {
            Lexer1616 lx(t.src);
            auto toks = lx.lexAll();
            Parser ps(std::move(toks), debug);
            Program16 prog = ps.parseProgram16();

            std::cout << "==============================\n";
            std::cout << t.name << "\n";
            printProgram16(prog);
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

int runParseLALRSource(const std::string& src, bool debug) {
    try {
        Lexer1616 lx(src);
        auto toks = lx.lexAll();
        Parser ps(std::move(toks), debug);
        Program16 prog = ps.parseProgram16();

        printProgram16(prog);
        std::cout << "OK\n";
        return 0;
    }
    catch (const std::exception& e) {
        std::cout << "FAILED: " << e.what() << "\n";
        return 1;
    }
}
