#include <gtest.h>
#include <string>
#include <map>
#include <stdexcept>
#include "translator.h"

TEST(TranslatorArithmetic, BasicOperations) {
    EXPECT_DOUBLE_EQ(calculate("2 + 2"), 4.0);
    EXPECT_DOUBLE_EQ(calculate("10 - 3"), 7.0);
    EXPECT_DOUBLE_EQ(calculate("4 * 5"), 20.0);
    EXPECT_DOUBLE_EQ(calculate("15 / 3"), 5.0);
    EXPECT_DOUBLE_EQ(calculate("7 / 2"), 3.5);
}

TEST(TranslatorArithmetic, OperatorPrecedenceAndAssociativity) {
    EXPECT_DOUBLE_EQ(calculate("2 + 3 * 4"), 14.0);
    EXPECT_DOUBLE_EQ(calculate("2 * 3 + 4"), 10.0);
    EXPECT_DOUBLE_EQ(calculate("10 - 4 - 3"), 3.0); 
    EXPECT_DOUBLE_EQ(calculate("24 / 6 / 2"), 2.0);
    EXPECT_DOUBLE_EQ(calculate("2 + 3 * 4 - 10 / 2"), 9.0);
}

TEST(TranslatorArithmetic, ParenthesesAndWhitespace) {
    EXPECT_DOUBLE_EQ(calculate("(2 + 3) * 4"), 20.0);
    EXPECT_DOUBLE_EQ(calculate("((2 + 3) * (4 - 1)) / 3"), 5.0);
    EXPECT_DOUBLE_EQ(calculate("(((42)))"), 42.0);
    EXPECT_DOUBLE_EQ(calculate("   (  2+3 )*4   "), 20.0);
    EXPECT_DOUBLE_EQ(calculate("\t10\n-\t(2*3)\r"), 4.0);
}

TEST(TranslatorArithmetic, FloatingPointNumbers) {
    EXPECT_DOUBLE_EQ(calculate("0.5 + 0.25"), 0.75);
    EXPECT_DOUBLE_EQ(calculate("3.14 * 2.0"), 6.28);
    EXPECT_DOUBLE_EQ(calculate("0.1 + 0.2"), 0.30000000000000004);
    EXPECT_NEAR(calculate("0.1 + 0.2"), 0.3, 1e-9);
    EXPECT_DOUBLE_EQ(calculate("5.0 / 2.0"), 2.5);
    EXPECT_DOUBLE_EQ(calculate("0.0001 * 10000"), 1.0);
    EXPECT_DOUBLE_EQ(calculate("0 / 5"), 0.0);
}

TEST(TranslatorPower, ExponentiationAndAssociativity) {
    EXPECT_DOUBLE_EQ(calculate("2 ^ 3"), 8.0);
    EXPECT_DOUBLE_EQ(calculate("5 ^ 0"), 1.0);
    EXPECT_DOUBLE_EQ(calculate("0 ^ 5"), 0.0);
    EXPECT_DOUBLE_EQ(calculate("9 ^ 0.5"), 3.0);
    EXPECT_DOUBLE_EQ(calculate("2 ^ -3"), 0.125);
    EXPECT_DOUBLE_EQ(calculate("2 * 3 ^ 2"), 18.0);
    EXPECT_DOUBLE_EQ(calculate("(2 * 3) ^ 2"), 36.0);
    EXPECT_DOUBLE_EQ(calculate("2 ^ 3 ^ 2"), 512.0);
    EXPECT_DOUBLE_EQ(calculate("-2 ^ 2"), -4.0);
    EXPECT_DOUBLE_EQ(calculate("(-2) ^ 2"), 4.0);
}

TEST(TranslatorConstantsAndFunctions, Constants) {
    EXPECT_NEAR(calculate("PI"), 3.141592653589793, 1e-9);
    EXPECT_NEAR(calculate("E"), 2.718281828459045, 1e-9);
    EXPECT_NEAR(calculate("FI"), 1.618033988749895, 1e-9);
    EXPECT_NEAR(calculate("2 * PI"), 6.283185307179586, 1e-9);
    EXPECT_NEAR(calculate("FI ^ 2 - FI"), 1.0, 1e-9); 
}

TEST(TranslatorConstantsAndFunctions, ExpAndLog) { 
    EXPECT_DOUBLE_EQ(calculate("exp(0)"), 1.0); 
    EXPECT_NEAR(calculate("exp(1)"), 2.718281828459045, 1e-9);
    EXPECT_NEAR(calculate("exp(-1) * E"), 1.0, 1e-9);
    EXPECT_DOUBLE_EQ(calculate("log(2, 8)"), 3.0); 
    EXPECT_DOUBLE_EQ(calculate("log(10, 100)"), 2.0);
    EXPECT_DOUBLE_EQ(calculate("log(2, 3 + 5)"), 3.0);
    EXPECT_NEAR(calculate("log(E, exp(5))"), 5.0, 1e-9); 
} 


TEST(TranslatorUnary, UnaryPlusAndMinus) {
    EXPECT_DOUBLE_EQ(calculate("-5"), -5.0);
    EXPECT_DOUBLE_EQ(calculate("+5"), 5.0);
    EXPECT_DOUBLE_EQ(calculate("-5 + 3"), -2.0);
    EXPECT_DOUBLE_EQ(calculate("3 + -5"), -2.0);
    EXPECT_DOUBLE_EQ(calculate("3 * -5"), -15.0);
    EXPECT_DOUBLE_EQ(calculate("-3 * -5"), 15.0);
    EXPECT_DOUBLE_EQ(calculate("-(2 + 3)"), -5.0);
    EXPECT_DOUBLE_EQ(calculate("+(2 + 3)"), 5.0);
    EXPECT_DOUBLE_EQ(calculate("-(-5)"), 5.0);
    EXPECT_DOUBLE_EQ(calculate("10 / -2 + (+3)"), -2.0);
    EXPECT_DOUBLE_EQ(calculate("--5"), 5.0);
    EXPECT_DOUBLE_EQ(calculate("-+5"), -5.0); 
    EXPECT_DOUBLE_EQ(calculate("+-5"), -5.0); 
}


TEST(TranslatorVariables, SingleAndMultipleVariables) {
    std::map<std::string, double> vars = {
        {"x", 10.0},
        {"y", 2.5},
        {"alpha", -4.0},
        {"unused", 999.0}
    };

    EXPECT_DOUBLE_EQ(calculate("x", vars), 10.0);
    EXPECT_DOUBLE_EQ(calculate("x + y * 2", vars), 15.0);
    EXPECT_DOUBLE_EQ(calculate("-alpha * (x - y)", vars), 30.0);
    EXPECT_DOUBLE_EQ(calculate("alpha / y", vars), -1.6);

    vars["x"] = calculate("x + 3", vars);
    EXPECT_DOUBLE_EQ(calculate("x * 2", vars), 26.0);
}


TEST(TranslatorPipeline, TokenizeAndToPostfixStructure) {
    auto tokens = tokenize("(2 + x) * -3");
    ASSERT_EQ(tokens.size(), 8);
    EXPECT_EQ(tokens[0]->type, TokenType::LPAREN);
    EXPECT_EQ(tokens[1]->type, TokenType::NUMBER);
    EXPECT_EQ(tokens[2]->type, TokenType::BIN_OP);
    EXPECT_EQ(tokens[3]->type, TokenType::VARIABLE);
    EXPECT_EQ(tokens[4]->type, TokenType::RPAREN);
    EXPECT_EQ(tokens[5]->type, TokenType::BIN_OP);
    EXPECT_EQ(tokens[6]->type, TokenType::UNAR_OP);
    EXPECT_EQ(tokens[7]->type, TokenType::NUMBER);

    auto postfix = toPostfix(tokens);
    ASSERT_EQ(postfix.size(), 6);
    EXPECT_EQ(postfix[0]->str_val, "2");
    EXPECT_EQ(postfix[1]->str_val, "x");
    EXPECT_EQ(postfix[2]->str_val, "+");
    EXPECT_EQ(postfix[3]->str_val, "3");
    EXPECT_EQ(postfix[4]->type, TokenType::UNAR_OP);
    EXPECT_EQ(postfix[5]->str_val, "*");

    std::map<std::string, double> vars = {{"x", 5.0}};
    EXPECT_DOUBLE_EQ(evaluatePostfix(postfix, vars), -21.0);
}


TEST(TranslatorErrors, LexicalErrors) {
    EXPECT_THROW(calculate("2 $ 3"), std::runtime_error);
    EXPECT_THROW(calculate("2 & 3"), std::runtime_error);
    EXPECT_THROW(calculate("10 % 3"), std::runtime_error);
    EXPECT_THROW(calculate("a = 5"), std::runtime_error); 

    EXPECT_THROW(calculate(".5 + 1"), std::runtime_error);
    EXPECT_THROW(calculate("5. + 1"), std::runtime_error);
    EXPECT_THROW(calculate("."), std::runtime_error);
    EXPECT_THROW(calculate("5..2"), std::runtime_error);
    EXPECT_THROW(calculate("5.2.3"), std::runtime_error);
}

TEST(TranslatorErrors, SyntaxAndParenthesesErrors) {
    EXPECT_THROW(calculate("(2 + 3"), std::runtime_error);
    EXPECT_THROW(calculate("2 + 3)"), std::runtime_error);
    EXPECT_THROW(calculate("((2 + 3)"), std::runtime_error);
    EXPECT_THROW(calculate("(2 + 3))"), std::runtime_error);
    EXPECT_THROW(calculate(")("), std::runtime_error);
    EXPECT_THROW(calculate("()"), std::runtime_error);
    EXPECT_THROW(calculate("2 + ()"), std::runtime_error);
    EXPECT_THROW(calculate("(2 + )"), std::runtime_error);
    EXPECT_THROW(calculate("2, 3"), std::runtime_error); 
    EXPECT_THROW(calculate("(2, 3)"), std::runtime_error);
    EXPECT_THROW(calculate(""), std::runtime_error);
    EXPECT_THROW(calculate("   "), std::runtime_error);
}

TEST(TranslatorErrors, EvaluationErrors) {
    EXPECT_THROW(calculate("10 / 0"), std::runtime_error);
    EXPECT_THROW(calculate("10 / (5 - 5)"), std::runtime_error);
    EXPECT_THROW(calculate("1 / (0.5 - 0.25 * 2)"), std::runtime_error);
    EXPECT_THROW(calculate("0 ^ -1"), std::runtime_error);
    EXPECT_THROW(calculate("log(1, 5)"), std::runtime_error);
    EXPECT_THROW(calculate("log(-2, 8)"), std::runtime_error); 
    EXPECT_THROW(calculate("log(2, -8)"), std::runtime_error); 
    EXPECT_THROW(calculate("log(2, 0)"), std::runtime_error);
    EXPECT_THROW(calculate("log(2)"), std::runtime_error);
    EXPECT_THROW(calculate("log(1, 2, 3)"), std::runtime_error);
    EXPECT_THROW(calculate("exp()"), std::runtime_error);

    EXPECT_THROW(calculate("x + 1"), std::runtime_error);
    std::map<std::string, double> vars = {{"a", 1.0}};
    EXPECT_THROW(calculate("a + b", vars), std::runtime_error);

    EXPECT_THROW(calculate("2 + * 3"), std::runtime_error);
    EXPECT_THROW(calculate("2 +"), std::runtime_error);
    EXPECT_THROW(calculate("2 ^"), std::runtime_error);
    EXPECT_THROW(calculate("^ 2"), std::runtime_error);
    EXPECT_THROW(calculate("* 2"), std::runtime_error);
    EXPECT_THROW(calculate("2 3"), std::runtime_error);
    EXPECT_THROW(calculate("2x"), std::runtime_error); 
    EXPECT_THROW(calculate("x2"), std::runtime_error);
    EXPECT_THROW(calculate("(2)(3)"), std::runtime_error);
    EXPECT_THROW(calculate("-"), std::runtime_error);
}


TEST(TranslatorStress, LongChainOfOperations) {
    const int N = 2000;
    std::string expr = "1";
    for (int i = 1; i < N; ++i) {
        expr += " + 1";
    }
    EXPECT_DOUBLE_EQ(calculate(expr), static_cast<double>(N));
}

TEST(TranslatorStress, DeeplyNestedParentheses) {
    const int DEPTH = 300;
    std::string expr;
    expr.append(DEPTH, '(');
    expr += "1 + 2";
    expr.append(DEPTH, ')');

    EXPECT_DOUBLE_EQ(calculate(expr), 3.0);
}

TEST(TranslatorStress, AlternatingOperationsAndVariables) {
    std::map<std::string, double> vars = {{"x", 42.5}};
    const int PAIRS = 500;
    std::string expr = "x";
    for (int i = 0; i < PAIRS; ++i) {
        expr += " - x + x";
    }
    EXPECT_DOUBLE_EQ(calculate(expr, vars), 42.5);
}

TEST(TranslatorStress, ManyUnaryOperators) {
    const int COUNT = 100; 
    std::string expr;
    for (int i = 0; i < COUNT; ++i) {
        expr += "-(";
    }
    expr += "7";
    expr.append(COUNT, ')');

    EXPECT_DOUBLE_EQ(calculate(expr), 7.0);
}

TEST(TranslatorTest, SinFunction) {
    EXPECT_NEAR(calculate("sin(0)"), 0.0, 1e-9);
    EXPECT_NEAR(calculate("sin(PI / 2)"), 1.0, 1e-9);
    EXPECT_NEAR(calculate("sin(PI)"), 0.0, 1e-9);
    EXPECT_NEAR(calculate("sin(-PI / 2)"), -1.0, 1e-9);
    EXPECT_NEAR(calculate("2 * sin(PI / 6) + 1"), 2.0, 1e-9);
}

TEST(TranslatorTest, PowerNaNAndDomainErrors) {
    EXPECT_THROW(calculate("(-1)^(-1/2)"), std::runtime_error);
    EXPECT_THROW(calculate("(-1)^(1/2)"), std::runtime_error);
    EXPECT_THROW(calculate("(-4)^0.5"), std::runtime_error);
    EXPECT_THROW(calculate("0^(-1)"), std::runtime_error);
    EXPECT_THROW(calculate("exp(1000)"), std::runtime_error);
}