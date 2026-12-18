#pragma once
#include <string>
#include <memory>

enum class TokenType { NUMBER, VARIABLE, BIN_OP, UNAR_OP, LPAREN, RPAREN, FUNCTION, COMMA };

class Token {
public:
    TokenType type;
    std::string str_val;
    Token(TokenType t, std::string v) : type(t), str_val(v) {}
    virtual ~Token() = default;
};


class Operand : public Token {
public:
    Operand(TokenType t, std::string v) : Token (t, v) {}
};


class Number : public Operand {
public:
    double value;
    Number(std::string v) : Operand(TokenType::NUMBER, v), value(std::stod(v)) {} // string to double
};


class Variable : public Operand {
public:
    Variable(std::string v) : Operand(TokenType::VARIABLE, v) {}
};

// Операторы
class Operator : public Token {
public:
    int priority;
    Operator(TokenType t, std::string v, int p) : Token(t, v), priority(p) {}
};

class BinOp : public Operator {
public:
    BinOp(std::string v, int p) : Operator(TokenType::BIN_OP, v, p) {}
};

class UnarOp : public Operator {
public:
    UnarOp(std::string v, int p) : Operator(TokenType::UNAR_OP, v, p) {}
};

// Скобки
class Paren : public Token {
public:
    Paren(TokenType t, std::string v) : Token(t, v) {}
};

// Функции
class Function : public Token {
public:
    Function(std::string v) : Token(TokenType::FUNCTION, v) {}
};