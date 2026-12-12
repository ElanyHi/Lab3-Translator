#pragma once
#include <string>
#include <map>
#include <memory>
#include <cctype>
#include <stdexcept>
#include <cmath>

#include "MyVector.h"
#include "stack.h"
#include "token.h"

enum class StatusLexAnalysis { START, INT, FRAC_START, FRAC, ERROR };

inline double safePow(double base, double exp) {
    if (base == 0.0 && exp < 0.0) {
        throw std::runtime_error("Evaluation error: division by zero in power");
    }
    if (base < 0.0 && std::floor(exp) != exp) {
        throw std::runtime_error("Evaluation error: negative base with non-integer exponent");
    }
    double res = std::pow(base, exp);
    if (std::isnan(res) || std::isinf(res)) {
        throw std::runtime_error("Evaluation error: power result is NaN or Inf");
    }
    return res;
}

inline MyVector<std::shared_ptr<Token>> tokenize(const std::string& expr) {
    MyVector<std::shared_ptr<Token>> tokens;
    StatusLexAnalysis status = StatusLexAnalysis::START;
    std::string current_num = "";

    for (size_t i = 0; i < expr.length(); ++i) {
        char c = expr[i];
        if (std::isspace(static_cast<unsigned char>(c))) continue;

        if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') {
            current_num += c;

            if (c == '.') {
                if (status == StatusLexAnalysis::INT) status = StatusLexAnalysis::FRAC_START;
                else if (status == StatusLexAnalysis::START) throw std::runtime_error("Lexical error: number cannot start with a dot");
                else throw std::runtime_error("Lexical error: multiple dots in number");
            } else {
                if (status == StatusLexAnalysis::START) status = StatusLexAnalysis::INT;
                else if (status == StatusLexAnalysis::FRAC_START) status = StatusLexAnalysis::FRAC;
            }

            if (i + 1 == expr.length() || (!std::isdigit(static_cast<unsigned char>(expr[i + 1])) && expr[i + 1] != '.')) {
                if (status == StatusLexAnalysis::FRAC_START) {
                    throw std::runtime_error("Lexical error: number cannot end with a dot");
                }
                tokens.push_back(std::make_shared<Number>(current_num));
                current_num = "";
                status = StatusLexAnalysis::START;
            }
            continue;
        }

        if (std::isalpha(static_cast<unsigned char>(c))) {
            std::string var_name = "";
            while (i < expr.length() && std::isalpha(static_cast<unsigned char>(expr[i]))) {
                var_name += expr[i++];
            }
            i--;
            if (var_name == "PI") tokens.push_back(std::make_shared<Number>("3.14159265358979323846"));
            else if (var_name == "E") tokens.push_back(std::make_shared<Number>("2.71828182845904523536"));
            else if (var_name == "FI") tokens.push_back(std::make_shared<Number>("1.61803398874989484820"));
            else if (var_name == "exp" || var_name == "log" || var_name == "sin") {
                tokens.push_back(std::make_shared<Function>(var_name));
            }
            else tokens.push_back(std::make_shared<Variable>(var_name));
            continue;
        }

        if (c == '(') {
            tokens.push_back(std::make_shared<Paren>(TokenType::LPAREN, "("));
            continue;
        }
        if (c == ')') {
            tokens.push_back(std::make_shared<Paren>(TokenType::RPAREN, ")"));
            continue;
        }
        if (c == ',') {
            tokens.push_back(std::make_shared<Token>(TokenType::COMMA, ","));
            continue;
        }

        if (c == '+' || c == '-' || c == '*' || c == '/' || c == '^') {
            bool is_unary = false;
            if (c == '+' || c == '-') {
                if (tokens.empty() || tokens.back()->type == TokenType::LPAREN || tokens.back()->type == TokenType::BIN_OP
                    || tokens.back()->type == TokenType::UNAR_OP || tokens.back()->type == TokenType::COMMA) {
                    is_unary = true;
                }
            }

            if (is_unary) {
                tokens.push_back(std::make_shared<UnarOp>(std::string(1, c), 3));
            } else {
                int priority = (c == '^') ? 4 : ((c == '*' || c == '/') ? 2 : 1);
                tokens.push_back(std::make_shared<BinOp>(std::string(1, c), priority));
            }
            continue;
        }
        throw std::runtime_error("Lexical error: unknown character '" + std::string(1, c) + "'");
    }
    return tokens;
}

inline MyVector<std::shared_ptr<Token>> toPostfix(const MyVector<std::shared_ptr<Token>>& tokens) {
    MyVector<std::shared_ptr<Token>> postfix;
    Stack<std::shared_ptr<Token>> op_stack;

    for (const auto& token : tokens) {
        if (token->type == TokenType::NUMBER || token->type == TokenType::VARIABLE) {
            postfix.push_back(token);
        }
        else if (token->type == TokenType::FUNCTION) {
            op_stack.push(token);
        }
        else if (token->type == TokenType::COMMA) {
            while (!op_stack.empty() && op_stack.top()->type != TokenType::LPAREN) {
                postfix.push_back(op_stack.top());
                op_stack.pop();
            }
            if (op_stack.empty()) throw std::runtime_error("Syntax error: misplaced comma");
        }
        else if (token->type == TokenType::LPAREN) {
            op_stack.push(token);
        }
        else if (token->type == TokenType::RPAREN) {
            while (!op_stack.empty() && op_stack.top()->type != TokenType::LPAREN) {
                postfix.push_back(op_stack.top());
                op_stack.pop();
            }
            if (op_stack.empty()) throw std::runtime_error("Syntax error: mismatched parentheses");
            op_stack.pop();
            if (!op_stack.empty() && op_stack.top()->type == TokenType::FUNCTION) {
                postfix.push_back(op_stack.top());
                op_stack.pop();
            }
        }
        else if (token->type == TokenType::BIN_OP || token->type == TokenType::UNAR_OP) {
            auto current_op = std::static_pointer_cast<Operator>(token);

            if (current_op->type != TokenType::UNAR_OP) {
                while (!op_stack.empty() && op_stack.top()->type != TokenType::LPAREN) {
                    auto stack_op = std::static_pointer_cast<Operator>(op_stack.top());
                    bool is_right_assoc = (current_op->str_val == "^");
                    bool should_pop = is_right_assoc
                        ? (stack_op->priority > current_op->priority)
                        : (stack_op->priority >= current_op->priority);
                    if (should_pop) {
                        postfix.push_back(op_stack.top());
                        op_stack.pop();
                    } else {
                        break;
                    }
                }
            }
            op_stack.push(token);
        }
    }

    while (!op_stack.empty()) {
        if (op_stack.top()->type == TokenType::LPAREN) throw std::runtime_error("Syntax error: mismatched parentheses");
        postfix.push_back(op_stack.top());
        op_stack.pop();
    }

    return postfix;
}

inline double evaluatePostfix(const MyVector<std::shared_ptr<Token>>& postfix, const std::map<std::string, double>& variables = {}) {
    Stack<double> calculator_stack;

    for (const auto& token : postfix) {
        if (token->type == TokenType::NUMBER) {
            calculator_stack.push(std::static_pointer_cast<Number>(token)->value);
        }
        else if (token->type == TokenType::VARIABLE) {
            std::string var_name = token->str_val;
            if (variables.find(var_name) == variables.end()) {
                throw std::runtime_error("Evaluation error: unknown variable '" + var_name + "'");
            }
            calculator_stack.push(variables.at(var_name));
        }
        else if (token->type == TokenType::UNAR_OP) {
            if (calculator_stack.empty()) throw std::runtime_error("Evaluation error: invalid expression");
            double val = calculator_stack.top();
            calculator_stack.pop();

            if (token->str_val == "-") calculator_stack.push(-val);
            else if (token->str_val == "+") calculator_stack.push(val);
        }
        else if (token->type == TokenType::FUNCTION) {
            if (token->str_val == "exp") {
                if (calculator_stack.empty()) throw std::runtime_error("Evaluation error: missing argument for exp");
                double val = calculator_stack.top(); calculator_stack.pop();
                double res = std::exp(val);
                if (std::isnan(res) || std::isinf(res)) throw std::runtime_error("Evaluation error: exp overflow");
                calculator_stack.push(res);
            }
            else if (token->str_val == "sin") {
                if (calculator_stack.empty()) throw std::runtime_error("Evaluation error: missing argument for sin");
                double val = calculator_stack.top(); calculator_stack.pop();
                calculator_stack.push(std::sin(val));
            }
            else if (token->str_val == "log") {
                if (calculator_stack.size() < 2) throw std::runtime_error("Evaluation error: log requires 2 arguments");
                double b = calculator_stack.top(); calculator_stack.pop();
                double a = calculator_stack.top(); calculator_stack.pop();
                if (a <= 0 || a == 1 || b <= 0) {
                    throw std::runtime_error("Evaluation error: invalid arguments for log");
                }
                calculator_stack.push(std::log(b) / std::log(a));
            }
        }
        else if (token->type == TokenType::BIN_OP) {
            if (calculator_stack.size() < 2) throw std::runtime_error("Evaluation error: missing operands");
            double right = calculator_stack.top(); calculator_stack.pop();
            double left = calculator_stack.top(); calculator_stack.pop();

            if (token->str_val == "+") calculator_stack.push(left + right);
            else if (token->str_val == "-") calculator_stack.push(left - right);
            else if (token->str_val == "*") calculator_stack.push(left * right);
            else if (token->str_val == "/") {
                if (right == 0) throw std::runtime_error("Evaluation error: division by zero");
                calculator_stack.push(left / right);
            }
            else if (token->str_val == "^") {
                calculator_stack.push(safePow(left, right));
            }
        }
    }

    if (calculator_stack.size() != 1) throw std::runtime_error("Evaluation error: malformed expression");
    double result = calculator_stack.top();
    if (std::isnan(result) || std::isinf(result)) {
        throw std::runtime_error("Evaluation error: result is NaN or Inf");
    }
    return result;
}

inline double calculate(const std::string& expr, const std::map<std::string, double>& vars = {}) {
    auto tokens = tokenize(expr);
    auto postfix = toPostfix(tokens);
    return evaluatePostfix(postfix, vars);
}