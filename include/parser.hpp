#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>
#include <vector>
#include "token.hpp"

class parser {
private:
    std::vector<Token> tokens;
    int position;

    // توابع پایه حرکت بین توکن‌ها
    Token currentToken();
    Token advance();
    bool isAtEnd();

    bool check(Token_type type);
    bool match(Token_type type);
    Token consume(Token_type type, std::string ErrorMessage);

    // بررسی مقدار دقیق توکن
    bool checkLexeme(const std::string& lexeme);
    bool matchLexeme(const std::string& lexeme);

    // مدیریت خطا
    void report_error(std::string Message);

    // قواعد اصلی گرامر
    void parseDeclaration();
    void parseGlobalVariableDeclaration();
    void parseFunctionDeclaration();
    void parseFunctionHeader();
    void parseBlock();
    void parseBlockItem();
    void parseLocalVariableDeclaration();
    void parseStatement();

    // انواع دستورات
    void parseExpressionStatement();
    void parseReturnStatement();
    void parsePrintStatement();
    void parseIfStatement();
    void parseForStatement();

    // قواعد انواع داده
    void parseVariableType();
    void parseReturnType();
    void parseAtomicType();
    void parseParameterType();

    // پارامترهای تابع
    void parseParameterList();
    void parseParameter();

    // مقداردهی اولیه
    void parseInitializer();
    void parseArrayInitializer();

    // قواعد عبارت‌ها
    void parseExpression();
    void parseAssignmentExpression();
    void parseLogicalOrExpression();
    void parseLogicalAndExpression();
    void parseEqualityExpression();
    void parseRelationalExpression();
    void parseAdditiveExpression();
    void parseMultiplicativeExpression();
    void parsePowerExpression();
    void parseUnaryExpression();
    void parsePostfixExpression();
    void parsePrimaryExpression();
    void parseArgumentList();
    void parsePostfixBase();

public:
    parser(std::vector<Token> tokens);

    void parserProgram();
};

#endif