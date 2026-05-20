#include "1_4lexspec.hpp"

#include <iostream>
#include <regex>
#include <string>
#include <vector>
using namespace std;

enum class LexToken14 {
    KW_FN, KW_RETURN, KW_IF, KW_ELSE, KW_WHILE, KW_VAR,
    IDENT, INT, FLOAT, STRING,
    EQEQ, NEQ, LE, GE, ANDAND, OROR,
    ASSIGN, PLUS, MINUS, STAR, SLASH, PERCENT, LT, GT, NOT,
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACK, RBRACK,
    COMMA, SEMI, COLON,
    END, ERROR
};

struct Token14 { LexToken14 tokenClass; string lexeme; };

static string tokenName(LexToken14 t) {
    switch (t) {
    case LexToken14::KW_FN: return "KW_FN";
    case LexToken14::KW_RETURN: return "KW_RETURN";
    case LexToken14::KW_IF: return "KW_IF";
    case LexToken14::KW_ELSE: return "KW_ELSE";
    case LexToken14::KW_WHILE: return "KW_WHILE";
    case LexToken14::KW_VAR: return "KW_VAR";
    case LexToken14::IDENT: return "IDENT";
    case LexToken14::INT: return "INT";
    case LexToken14::FLOAT: return "FLOAT";
    case LexToken14::STRING: return "STRING";
    case LexToken14::EQEQ: return "==";
    case LexToken14::NEQ: return "!=";
    case LexToken14::LE: return "<=";
    case LexToken14::GE: return ">=";
    case LexToken14::ANDAND: return "&&";
    case LexToken14::OROR: return "||";
    case LexToken14::ASSIGN: return "=";
    case LexToken14::PLUS: return "+";
    case LexToken14::MINUS: return "-";
    case LexToken14::STAR: return "*";
    case LexToken14::SLASH: return "/";
    case LexToken14::PERCENT: return "%";
    case LexToken14::LT: return "<";
    case LexToken14::GT: return ">";
    case LexToken14::NOT: return "!";
    case LexToken14::LPAREN: return "(";
    case LexToken14::RPAREN: return ")";
    case LexToken14::LBRACE: return "{";
    case LexToken14::RBRACE: return "}";
    case LexToken14::LBRACK: return "[";
    case LexToken14::RBRACK: return "]";
    case LexToken14::COMMA: return ",";
    case LexToken14::SEMI: return ";";
    case LexToken14::COLON: return ":";
    case LexToken14::END: return "END";
    default: return "ERROR";
    }
}

struct Rule14 {
    LexToken14 tokenClass;
    regex re;
    bool skip = false;
};

void runLexer() {
    vector<Rule14> Rule14s = {
        // пустые последовательности
        {LexToken14::ERROR, regex(R"(^[\t\r\n ]+)"), true},
        {LexToken14::ERROR, regex(R"(^//[^\n]*)"), true},
        {LexToken14::ERROR, regex(R"(^/\*[\s\S]*?\*/)"), true},

            // ключевые слова
            {LexToken14::KW_FN,     regex(R"(^fn\b)")},
            {LexToken14::KW_RETURN, regex(R"(^return\b)")},
            {LexToken14::KW_IF,     regex(R"(^if\b)")},
            {LexToken14::KW_ELSE,   regex(R"(^else\b)")},
            {LexToken14::KW_WHILE,  regex(R"(^while\b)")},
            {LexToken14::KW_VAR,    regex(R"(^var\b)")},

                // литералы
                {LexToken14::STRING, regex(R"(^\"[^\"]*\")") },
                {LexToken14::FLOAT,  regex(R"(^((\d+\.\d*|\.\d+)([eE][+-]?\d+)?|\d+[eE][+-]?\d+))") },
                {LexToken14::INT,    regex(R"(^\d+)")},
                {LexToken14::IDENT,  regex(R"(^[a-zA-Z_]\w*)")},

                        // операторы
                        {LexToken14::EQEQ,   regex(R"(^==)")},
                        {LexToken14::NEQ,    regex(R"(^!=)")},
                        {LexToken14::LE,     regex(R"(^<=)")},
                        {LexToken14::GE,     regex(R"(^>=)")},
                        {LexToken14::ANDAND, regex(R"(^&&)")},
                        {LexToken14::OROR,   regex(R"(^\|\|)")},
                        {LexToken14::ASSIGN, regex(R"(^=)")},
                        {LexToken14::PLUS,   regex(R"(^\+)")},
                        {LexToken14::MINUS,  regex(R"(^-)")},
                        {LexToken14::STAR,   regex(R"(^\*)")},
                        {LexToken14::SLASH,  regex(R"(^/)")},
                        {LexToken14::PERCENT,regex(R"(^%)")},
                        {LexToken14::LT,     regex(R"(^<)")},
                        {LexToken14::GT,     regex(R"(^>)")},
                        {LexToken14::NOT,    regex(R"(^!)")},


                            //пунктуация
                            {LexToken14::LPAREN, regex(R"(^\()")},
                            {LexToken14::RPAREN, regex(R"(^\))")},
                            {LexToken14::LBRACE, regex(R"(^\{)")},
                            {LexToken14::RBRACE, regex(R"(^\})")},
                            {LexToken14::LBRACK, regex(R"(^\[)")},
                            {LexToken14::RBRACK, regex(R"(^\])")},
                            {LexToken14::COMMA,  regex(R"(^,)")},
                            {LexToken14::SEMI,   regex(R"(^;)")},
                            {LexToken14::COLON,  regex(R"(^:)")},
                        };

        // Тест
        string input =
            R"(fn add(a: float, b: float) {
            return a + b;
        }
        var x = add(1.5, .25);
        var y = 1e3 + 2.0e-2;
        )";

    vector<Token14> out;
    size_t pos = 0;

    while (pos < input.size()) {
        const char* first = input.c_str() + pos;
        const char* last = input.c_str() + input.size();
        bool matched = false;

        for (auto& r : Rule14s) {
            cmatch m;
            if (regex_search(first, last, m, r.re) && m.position() == 0) {
                matched = true;
                string lex = m.str();
                pos += lex.size();
                if (!r.skip) out.push_back({ r.tokenClass, lex });
                break;
            }
        }

        if (!matched) {
            out.push_back({ LexToken14::ERROR, string(1, input[pos]) });
            pos++;
        }
    }

    out.push_back({ LexToken14::END, "" });

    for (auto& t : out) {
        cout << tokenName(t.tokenClass);
        if (!t.lexeme.empty()) cout << "  [" << t.lexeme << "]";
        cout << "\n";
    }
}
