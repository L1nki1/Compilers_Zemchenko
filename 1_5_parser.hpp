#pragma once

#include "1_5_ast.hpp"
#include "1_5_lexer.hpp"

#include <stdexcept>
#include <string>
#include <vector>

class Parser {
public:
    explicit Parser(std::vector<Token> toks) : toks_(std::move(toks)) {}

    Program parseProgram() {
        Program p;
        while (!match(TokKind::End)) {
            p.functions.push_back(parseFunction());
        }
        expect(TokKind::End);
        return p;
    }

    Program parserProgram() {
        return parseProgram();
    }

private:
    std::vector<Token> toks_;
    size_t pos_ = 0;

    const Token& peek() const { return toks_.at(pos_); }
    bool match(TokKind k) const { return peek().kind == k; }

    const Token& consume(TokKind k, const char* msg) {
        if (!match(k)) throw std::runtime_error(msg);
        return toks_.at(pos_++);
    }

    const Token& expect(TokKind k) {
        return consume(k, "Unexpected token");
    }

    Function parseFunction() {
        consume(TokKind::Fn, "Expected 'fn'");
        const Token& nameTok = consume(TokKind::Ident, "Expected function name (IDENT)");
        consume(TokKind::LParen, "Expected '(' after function name");

        std::vector<std::string> params;
        if (!match(TokKind::RParen)) {
            params = parseParamList();
        }

        consume(TokKind::RParen, "Expected ')' after params");
        consume(TokKind::LBrace, "Expected '{'");

        ExprPtr body = parseExpr();

        consume(TokKind::Semi, "Expected ';' after expression");
        consume(TokKind::RBrace, "Expected '}'");

        Function f;
        f.name = nameTok.text;
        f.params = std::move(params);
        f.body = std::move(body);
        return f;
    }

    std::vector<std::string> parseParamList() {
        std::vector<std::string> ps;
        const Token& t = consume(TokKind::Ident, "Expected param IDENT");
        ps.push_back(t.text);

        while (match(TokKind::Comma)) {
            expect(TokKind::Comma);
            const Token& t2 = consume(TokKind::Ident, "Expected param IDENT after ','");
            ps.push_back(t2.text);
        }
        return ps;
    }

    ExprPtr parseExpr() {
        ExprPtr lhs = parseTerm();
        while (match(TokKind::Plus)) {
            expect(TokKind::Plus);
            ExprPtr rhs = parseTerm();
            lhs = std::make_unique<BinaryExpr>('+', std::move(lhs), std::move(rhs));
        }
        return lhs;
    }

    ExprPtr parseTerm() {
        ExprPtr lhs = parseFactor();
        while (match(TokKind::Star)) {
            expect(TokKind::Star);
            ExprPtr rhs = parseFactor();
            lhs = std::make_unique<BinaryExpr>('*', std::move(lhs), std::move(rhs));
        }
        return lhs;
    }

    ExprPtr parseFactor() {
        if (match(TokKind::Int)) {
            const Token& t = expect(TokKind::Int);
            return std::make_unique<IntExpr>(t.intValue);
        }

        if (match(TokKind::Ident)) {
            const Token& t = expect(TokKind::Ident);

            if (match(TokKind::LParen)) {
                expect(TokKind::LParen);
                std::vector<ExprPtr> args;
                if (!match(TokKind::RParen)) {
                    args = parseArgList();
                }
                consume(TokKind::RParen, "Expected ')' after call args");
                return std::make_unique<CallExpr>(t.text, std::move(args));
            }

            return std::make_unique<VarExpr>(t.text);
        }

        if (match(TokKind::LParen)) {
            expect(TokKind::LParen);
            ExprPtr e = parseExpr();
            consume(TokKind::RParen, "Expected ')'");
            return e;
        }

        throw std::runtime_error("Expected factor");
    }

    std::vector<ExprPtr> parseArgList() {
        std::vector<ExprPtr> as;
        as.push_back(parseExpr());
        while (match(TokKind::Comma)) {
            expect(TokKind::Comma);
            as.push_back(parseExpr());
        }
        return as;
    }
};
