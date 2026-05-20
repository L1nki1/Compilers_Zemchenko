#pragma once

#include <cctype>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

enum class TokKind {
    Fn, Ident, Int,
    LParen, RParen, LBrace, RBrace,
    Comma, Semi,
    Plus, Star,
    End
};

struct Token {
    TokKind kind;
    std::string text;   // for Ident
    long long intValue; // for Int
};

class Lexer {
public:
    explicit Lexer(std::string src) : s_(std::move(src)) {}

    std::vector<Token> lexAll() {
        std::vector<Token> out;
        while (true) {
            skipWs();
            if (i_ >= s_.size()) {
                out.push_back(tok(TokKind::End));
                break;
            }

            char c = s_[i_];
            if (std::isalpha((unsigned char)c) || c == '_') {
                out.push_back(lexIdentOrKeyword());
            } else if (std::isdigit((unsigned char)c)) {
                out.push_back(lexInt());
            } else {
                switch (c) {
                case '(': out.push_back(tok1(TokKind::LParen)); break;
                case ')': out.push_back(tok1(TokKind::RParen)); break;
                case '{': out.push_back(tok1(TokKind::LBrace)); break;
                case '}': out.push_back(tok1(TokKind::RBrace)); break;
                case ',': out.push_back(tok1(TokKind::Comma)); break;
                case ';': out.push_back(tok1(TokKind::Semi)); break;
                case '+': out.push_back(tok1(TokKind::Plus)); break;
                case '*': out.push_back(tok1(TokKind::Star)); break;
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

    Token tok(TokKind k) { return Token{ k, "", 0 }; }

    Token tok1(TokKind k) {
        i_++;
        return tok(k);
    }

    Token lexIdentOrKeyword() {
        size_t start = i_;
        while (i_ < s_.size()) {
            char c = s_[i_];
            if (std::isalnum((unsigned char)c) || c == '_') i_++;
            else break;
        }

        std::string t = s_.substr(start, i_ - start);
        if (t == "fn") return Token{ TokKind::Fn, "", 0 };
        return Token{ TokKind::Ident, t, 0 };
    }

    Token lexInt() {
        size_t start = i_;
        while (i_ < s_.size() && std::isdigit((unsigned char)s_[i_])) i_++;

        long long v = std::stoll(s_.substr(start, i_ - start));
        return Token{ TokKind::Int, "", v };
    }
};
