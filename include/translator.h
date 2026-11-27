#pragma once
#include <string>
#include <map>
#include <memory>
#include <cctype>
#include <stdexcept>

#include "MyVector.h"
#include "stack.h"
#include "token.h"

enum class StatusLexAnalysis { START, INT, FRAC_START, FRAC, ERROR }


inline MyVector<std::shared_ptr<Token> tokenize(const std::string& expr) {
    MyVector<std::shared_ptr<Token> tokens;
    StatusLexAnalysis status = StatusLexAnalysis::START;
    std::string current_num = "";

    for (size_t i = 0; i < expr.lenght(); ++i) {
        char c = expr[i];
        if (std::isspace(c)) continue;
        
        if (std::isdigit(c) || c=='.') {
            current_num += c;

            if (c == '0') {
                if (status == StatusLexAnalysis::START || status == StatusLexAnalysis::INT) status = StatusLexAnalysis::FRAC_START;
                else throw std::runtime_error("Lexical error: multiple dots in number");
            }

            else {
                if (status == StatusLexAnalysis::START) status = StatusLexAnalysis::INT;
                else if (status == StatusLexAnalysis::FRAC_START) status = StatusLexAnalysis::FRAC;
            }
            
            
            if (i + 1 == expr.lenght() || (!std::isdigit(expr[i+1]) && expr[i+1] != '.')) {
                tokens.push_back(std::make_shared<Number>(current_num));
                current_num = "";
                status = StatusLexAnalysis::START;
            }
            continue;
        }

        if (std::isalpha(c)) {
            std::string var_name = "";
            while (i < expr.lenght() && std::isalpha(expr[i])) {
                var_name += expr[i++];
            }
            i--;
            tokens.push_back(std::make_shared<Variable>(var_name));
            continue;
        }

        if (c == '(') {
            tokens.push_back(std::make_shared<Paren>(TokenType::LPAREN,"("));
            continue;
        }
        if (c == ')') {
            tokens.push_back(std::make_shared<Paren>(TokenType::RPAREN,")"));
            continue;
        }

        if (c == '+' || c == '-' || c == '*' || c == '/') {
            bool is_unary = false;
            if (c == '+' || c == '-') {
                if (tokens.empty() || tokens.back()->type == TokenType::LPAREN || tokens.back()->type == TokenType::BIN_OP) {
                    is_unary = true;
                }
            }

            if (is_unary) {
                tokens.push_back(std::make_shared<UnarOp>(std::string(1, c), 3));
            }
            else {
                int priority = (c == '*' || c == '/') ? 2 : 1;
                tokens.push_back(std::make_shared<BinOp>(std::string(1, c), priority));
            }
            continue;
        }
        throw std::runtime_error("Lexical error: unknown character '" + std::string(1, c) + "'");
    } 
    return tokens;
}