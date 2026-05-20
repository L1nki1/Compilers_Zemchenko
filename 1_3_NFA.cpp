#include "1_3_nfa.hpp"

#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <unordered_set>
#include <initializer_list>

using namespace std;

// -------------------------------
// Общие утилиты
// -------------------------------
static bool isLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
static bool isDigit(char c) {
    return (c >= '0' && c <= '9');
}

// -------------------------------
// NFA (граф + epsilon-замыкание)
// -------------------------------
enum class EdgeKind {
    EPS,
    CHAR,
    LETTER,
    DIGIT
};

struct Edge {
    int to;
    EdgeKind kind;
    char ch; // для CHAR
};

struct NFA {
    vector<vector<Edge>> g;
    int start = 0;
    int accept = 0;

    explicit NFA(int n = 0) : g(n) {}

    void addEdge(int from, int to, EdgeKind kind, char ch = '\0') {
        g[from].push_back(Edge{ to, kind, ch });
    }

    static bool edgeMatches(const Edge& e, char c) {
        switch (e.kind) {
        case EdgeKind::EPS:   return false;
        case EdgeKind::CHAR:  return c == e.ch;
        case EdgeKind::LETTER:return isLetter(c);
        case EdgeKind::DIGIT: return isDigit(c);
        }
        return false;
    }

    void epsilonClosure(unordered_set<int>& states) const {
        vector<int> pendingStates(states.begin(), states.end());
        while (!pendingStates.empty()) {
            int v = pendingStates.back();
            pendingStates.pop_back();
            for (const auto& e : g[v]) {
                if (e.kind == EdgeKind::EPS && !states.count(e.to)) {
                    states.insert(e.to);
                    pendingStates.push_back(e.to);
                }
            }
        }
    }

    unordered_set<int> moveOnChar(const unordered_set<int>& states, char c) const {
        unordered_set<int> next;
        for (int v : states) {
            for (const auto& e : g[v]) {
                if (e.kind != EdgeKind::EPS && edgeMatches(e, c)) {
                    next.insert(e.to);
                }
            }
        }
        return next;
    }

    bool match(const string& s) const {
        unordered_set<int> cur{ start };
        epsilonClosure(cur);

        for (char c : s) {
            auto nxt = moveOnChar(cur, c);
            if (nxt.empty()) return false;
            epsilonClosure(nxt);
            cur = std::move(nxt);
        }
        return cur.count(accept) > 0;
    }
};

// =====================================================
// 1) Identifier = LETTER (LETTER|DIGIT)*
// =====================================================


static NFA buildIdentifierNFA() {
    // 0 --LETTER--> 1(accept)
    // 1 --LETTER--> 1
    // 1 --DIGIT --> 1
    NFA n(2);
    n.start = 0;
    n.accept = 1;
    n.addEdge(0, 1, EdgeKind::LETTER);
    n.addEdge(1, 1, EdgeKind::LETTER);
    n.addEdge(1, 1, EdgeKind::DIGIT);
    return n;
}

// =====================================================
// 2) EMAIL = LETTER+ '@' LETTER+ '.' (com|ru)
// =====================================================


static NFA buildEmailNFA() {
    // 0 start
    // 1 local (после первой буквы)
    // 2 after '@'
    // 3 domain (после первой буквы)
    // 4 after '.'
    // ветка com: 5 --c/C--> 6 --o/O--> 7 --m/M--> 9 accept
    // ветка ru : 8 --r/R-->10 --u/U--> 9 accept
    NFA n(11);
    n.start = 0;
    n.accept = 9;

    // local LETTER+
    n.addEdge(0, 1, EdgeKind::LETTER);
    n.addEdge(1, 1, EdgeKind::LETTER);

    // '@'
    n.addEdge(1, 2, EdgeKind::CHAR, '@');

    // domain LETTER+
    n.addEdge(2, 3, EdgeKind::LETTER);
    n.addEdge(3, 3, EdgeKind::LETTER);

    // '.'
    n.addEdge(3, 4, EdgeKind::CHAR, '.');

    // epsilon branch
    n.addEdge(4, 5, EdgeKind::EPS);  // com
    n.addEdge(4, 8, EdgeKind::EPS);  // ru

    // com
    n.addEdge(5, 6, EdgeKind::CHAR, 'c');
    n.addEdge(5, 6, EdgeKind::CHAR, 'C');
    n.addEdge(6, 7, EdgeKind::CHAR, 'o');
    n.addEdge(6, 7, EdgeKind::CHAR, 'O');
    n.addEdge(7, 9, EdgeKind::CHAR, 'm');
    n.addEdge(7, 9, EdgeKind::CHAR, 'M');

    // ru
    n.addEdge(8, 10, EdgeKind::CHAR, 'r');
    n.addEdge(8, 10, EdgeKind::CHAR, 'R');
    n.addEdge(10, 9, EdgeKind::CHAR, 'u');
    n.addEdge(10, 9, EdgeKind::CHAR, 'U');

    return n;
}

// -------------------------------
// Тест-раннер
// -------------------------------
static void runTests(const string& title,
    const vector<pair<string, bool>>& tests,
    const NFA& nfa)
{
    cout << "=== " << title << " ===\n";
    int pass = 0;

    for (const auto& [s, expected] : tests) {
        bool n = nfa.match(s);

        bool okN = (n == expected);

        cout << (okN ? "[PASSED] " : "[FAILED] ");
        cout << "\"" << s << "\"  expected=" << (expected ? "true" : "false")
            << "  NFA=" << (n ? "true" : "false");
        cout << "\n";

        if (okN) pass++;
    }

    cout << "Result: " << pass << "/" << (int)tests.size() << " passed\n\n";
}

void runNFA() {
    // Identifier
    NFA IdentifierNFA = buildIdentifierNFA();

    vector<pair<string, bool>> IdentifierTests = {
        {"f", true},
        {"func", true},
        {"A1", true},
        {"a0b9", true},
        {"Z999", true},
        {"", false},
        {"9abc", false},
        {"_x", false},       // '_' не буква
        {"ab_cd", false},    // '_' запрещён
        {"ab-12", false},    // '-' запрещён
        {"ab ", false},
        {"ab()", false}
    };

    // EMAIL
    NFA emailNFA = buildEmailNFA();

    vector<pair<string, bool>> emailTests = {
        {"a@b.com", true},
        {"john@site.ru", true},
        {"Alice@Example.com", true},
        {"x@y.ru", true},

        {"a@b.org", false},     // только com/ru
        {"a@.com", false},      // домен пуст
        {"@b.com", false},      // local пуст
        {"a@bcom", false},      // нет точки
        {"a@b.comx", false},    // лишние символы
        {"a1@b.com", false},    // local: только LETTER+
        {"a@b2.com", false},    // domain: только LETTER+
        {"a@b..com", false},    // в домене две точки (вообще точка запрещена в domain)
    };

    runTests("Identifier = LETTER (LETTER|DIGIT)*", IdentifierTests, IdentifierNFA);
    runTests("EMAIL = LETTER+ '@' LETTER+ '.' (com|ru)", emailTests, emailNFA);
}