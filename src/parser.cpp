
#include "parser.hpp"
#include <iostream>
#include <stdexcept>

parser::parser(std::vector<Token> tokens)
    : tokens(tokens), position(0) {}

bool parser::isAtEnd() {
    return position >= static_cast<int>(tokens.size());
}

Token parser::currentToken() {
    if (isAtEnd()) {
        throw std::runtime_error("Unexpected end of input");
    }

    return tokens[position];
}

Token parser::advance() {
    if (isAtEnd()) {
        throw std::runtime_error("Cannot advance past end of input");
    }

    return tokens[position++];
}

bool parser::check(Token_type type) {
    if (isAtEnd()) {
        return false;
    }

    return currentToken().type == type;
}

bool parser::match(Token_type type) {
    if (check(type)) {
        advance();
        return true;
    }

    return false;
}

Token parser::consume(Token_type type, std::string ErrorMessage) {
    if (check(type)) {
        return advance();
    }

    report_error(ErrorMessage);
    throw std::runtime_error(ErrorMessage);
}

bool parser::checkLexeme(const std::string& lexeme) {
    return !isAtEnd() &&
           currentToken().lexeme == lexeme;
}

bool parser::matchLexeme(const std::string& lexeme) {
    if (checkLexeme(lexeme)) {
        advance();
        return true;
    }

    return false;
}

void parser::report_error(std::string Message) {
    if (!isAtEnd()) {
        Token token = currentToken();

        std::cerr << "Syntax Error: " << Message
                  << " at Line: " << token.line
                  << ", Column: " << token.column
                  << std::endl;
    }
    else {
        std::cerr << "Syntax Error: " << Message
                  << " at the end of input"
                  << std::endl;
    }
}

// بررسی ساختار کلی برنامه
void parser::parserProgram() {
    while (!isAtEnd()) {
        parseDeclaration();
    }
}

// تشخیص تعریف متغیر یا تابع
void parser::parseDeclaration() {
    consume(Token_type::IDENTIFIER,
            "Expected identifier in declaration");

    if (!matchLexeme(":")) {
        report_error("Expected ':' after identifier");
        throw std::runtime_error("Expected ':' after identifier");
    }

    if (checkLexeme("function")) {
        parseFunctionDeclaration();
    }
    else {
        parseGlobalVariableDeclaration();
    }
}

// بررسی تعریف متغیر سراسری
void parser::parseGlobalVariableDeclaration() {
    parseVariableType();

    if (matchLexeme("=")) {
        parseInitializer();
    }

    if (!matchLexeme(";")) {
        report_error("Expected ';' after variable declaration");
        throw std::runtime_error(
            "Expected ';' after variable declaration"
        );
    }
}

// بررسی تعریف تابع
void parser::parseFunctionDeclaration() {
    consume(Token_type::KEYWORD,
            "Expected 'function' keyword");

    parseFunctionHeader();

    if (matchLexeme(";")) {
        return;
    }

    if (matchLexeme("=")) {
        parseBlock();
        return;
    }

    report_error("Expected ';' or '=' after function header");
    throw std::runtime_error(
        "Expected ';' or '=' after function header"
    );
}

// بررسی انواع داده ساده
void parser::parseAtomicType() {
    if (checkLexeme("integer") ||
        checkLexeme("string") ||
        checkLexeme("boolean") ||
        checkLexeme("char")) {

        advance();
    }
    else {
        report_error("Expected an atomic type");
        throw std::runtime_error("Expected an atomic type");
    }
}

// بررسی نوع متغیر
void parser::parseVariableType() {
    if (matchLexeme("array")) {
        if (!matchLexeme("[")) {
            report_error("Expected '[' after array");
            throw std::runtime_error("Expected '[' after array");
        }

        consume(Token_type::INTEGER_LITERAL,
                "Expected array size");

        if (!matchLexeme("]")) {
            report_error("Expected ']' after array size");
            throw std::runtime_error("Expected ']' after array size");
        }

        parseAtomicType();
    }
    else {
        parseAtomicType();
    }
}

// بررسی نوع خروجی تابع
void parser::parseReturnType() {
    if (matchLexeme("void")) {
        return;
    }

    parseAtomicType();
}

// بررسی نوع پارامتر
void parser::parseParameterType() {
    if (matchLexeme("array")) {
        if (!matchLexeme("[")) {
            report_error("Expected '[' after array");
            throw std::runtime_error("Expected '[' after array");
        }

        if (!matchLexeme("]")) {
            report_error("Expected ']' in array parameter type");
            throw std::runtime_error(
                "Expected ']' in array parameter type"
            );
        }

        parseAtomicType();
    }
    else {
        parseAtomicType();
    }
}

// بررسی یک پارامتر
void parser::parseParameter() {
    consume(Token_type::IDENTIFIER,
            "Expected parameter name");

    if (!matchLexeme(":")) {
        report_error("Expected ':' after parameter name");
        throw std::runtime_error(
            "Expected ':' after parameter name"
        );
    }

    parseParameterType();
}

// بررسی فهرست پارامترها
void parser::parseParameterList() {
    parseParameter();

    while (matchLexeme(",")) {
        parseParameter();
    }
}

// بررسی سرآیند تابع
void parser::parseFunctionHeader() {
    parseReturnType();

    if (!matchLexeme("(")) {
        report_error("Expected '(' after return type");
        throw std::runtime_error(
            "Expected '(' after return type"
        );
    }

    if (!checkLexeme(")")) {
        parseParameterList();
    }

    if (!matchLexeme(")")) {
        report_error("Expected ')' after parameter list");
        throw std::runtime_error(
            "Expected ')' after parameter list"
        );
    }
}

// بررسی مقداردهی اولیه
void parser::parseInitializer() {
    if (checkLexeme("{")) {
        parseArrayInitializer();
    }
    else {
        parseExpression();
    }
}

// بررسی مقداردهی اولیه آرایه
void parser::parseArrayInitializer() {
    if (!matchLexeme("{")) {
        report_error("Expected '{' at the beginning of array initializer");
        throw std::runtime_error(
            "Expected '{' at the beginning of array initializer"
        );
    }

    parseExpression();

    while (matchLexeme(",")) {
        parseExpression();
    }

    if (!matchLexeme("}")) {
        report_error("Expected '}' after array initializer");
        throw std::runtime_error(
            "Expected '}' after array initializer"
        );
    }
}

void parser::parseBlock() {

    if (!matchLexeme("{")) {
        report_error("Expected '{' at the beginning of block");
        throw std::runtime_error(
            "Expected '{' at the beginning of block"
        );
    }

    while (!checkLexeme("}") && !isAtEnd()) {
        parseBlockItem();
    }

    if (!matchLexeme("}")) {
        report_error("Expected '}' after block");
        throw std::runtime_error(
            "Expected '}' after block"
        );
    }
}

// تشخیص آیتم‌های داخل بلوک
void parser::parseBlockItem() {

    if (isAtEnd()) {
        report_error("Unexpected end of input inside block");
        throw std::runtime_error(
            "Unexpected end of input inside block"
        );
    }

    if (check(Token_type::IDENTIFIER)) {

        if (position + 1 < static_cast<int>(tokens.size()) &&
            tokens[position + 1].lexeme == ":") {

            parseLocalVariableDeclaration();
        }
        else {
            parseStatement();
        }
    }
    else {
        parseStatement();
    }
}

// بررسی تعریف متغیر محلی
void parser::parseLocalVariableDeclaration() {

    consume(Token_type::IDENTIFIER,
            "Expected variable name");

    if (!matchLexeme(":")) {
        report_error("Expected ':' after variable name");
        throw std::runtime_error(
            "Expected ':' after variable name"
        );
    }

    parseVariableType();

    if (matchLexeme("=")) {
        parseInitializer();
    }

    if (!matchLexeme(";")) {
        report_error("Expected ';' after variable declaration");
        throw std::runtime_error(
            "Expected ';' after variable declaration"
        );
    }
}

// تشخیص نوع دستور
void parser::parseStatement() {

    if (checkLexeme("return")) {
        parseReturnStatement();
    }
    else if (checkLexeme("print")) {
        parsePrintStatement();
    }
    else if (checkLexeme("if")) {
        parseIfStatement();
    }
    else if (checkLexeme("for")) {
        parseForStatement();
    }
    else if (checkLexeme("{")) {
        parseBlock();
    }
    else {
        parseExpressionStatement();
    }
}

// بررسی دستورهای عبارتی
void parser::parseExpressionStatement() {

    parseExpression();

    if (!matchLexeme(";")) {
        report_error("Expected ';' after expression");
        throw std::runtime_error(
            "Expected ';' after expression"
        );
    }
}

// بررسی دستور return
void parser::parseReturnStatement() {

    if (!matchLexeme("return")) {
        report_error("Expected 'return' keyword");
        throw std::runtime_error("Expected 'return' keyword");
    }

    if (!checkLexeme(";")) {
        parseExpression();
    }

    if (!matchLexeme(";")) {
        report_error("Expected ';' after return statement");
        throw std::runtime_error(
            "Expected ';' after return statement"
        );
    }
}

// بررسی دستور print
void parser::parsePrintStatement() {

    if (!matchLexeme("print")) {
        report_error("Expected 'print' keyword");
        throw std::runtime_error("Expected 'print' keyword");
    }

    parseExpression();

    while (matchLexeme(",")) {
        parseExpression();
    }

    if (!matchLexeme(";")) {
        report_error("Expected ';' after print statement");
        throw std::runtime_error(
            "Expected ';' after print statement"
        );
    }
}

// بررسی دستور if و if-else
void parser::parseIfStatement() {

    if (!matchLexeme("if")) {
        report_error("Expected 'if' keyword");
        throw std::runtime_error("Expected 'if' keyword");
    }

    if (!matchLexeme("(")) {
        report_error("Expected '(' after if");
        throw std::runtime_error("Expected '(' after if");
    }

    parseExpression();

    if (!matchLexeme(")")) {
        report_error("Expected ')' after if condition");
        throw std::runtime_error("Expected ')' after if condition");
    }

    parseStatement();

    if (matchLexeme("else")) {
        parseStatement();
    }
}

// بررسی دستور for
void parser::parseForStatement() {

    if (!matchLexeme("for")) {
        report_error("Expected 'for' keyword");
        throw std::runtime_error("Expected 'for' keyword");
    }

    if (!matchLexeme("(")) {
        report_error("Expected '(' after for");
        throw std::runtime_error("Expected '(' after for");
    }

    parseExpression();

    if (!matchLexeme(";")) {
        report_error("Expected ';' after initialization expression");
        throw std::runtime_error("Expected ';' after initialization expression");
    }

    parseExpression();

    if (!matchLexeme(";")) {
        report_error("Expected ';' after condition expression");
        throw std::runtime_error("Expected ';' after condition expression");
    }

    parseExpression();

    if (!matchLexeme(")")) {
        report_error("Expected ')' after for expressions");
        throw std::runtime_error("Expected ')' after for expressions");
    }

    parseStatement();
}

// نقطه ورود به تجزیه عبارت‌ها
void parser::parseExpression() {
    parseAssignmentExpression();
}

// بررسی عبارت انتساب
void parser::parseAssignmentExpression() {

    parseLogicalOrExpression();

    if (matchLexeme("=")) {
        parseAssignmentExpression();
    }
}

// بررسی عبارت منطقی OR
void parser::parseLogicalOrExpression() {

    parseLogicalAndExpression();

    while (matchLexeme("||")) {
        parseLogicalAndExpression();
    }
}

// بررسی عبارت منطقی AND
void parser::parseLogicalAndExpression() {

    parseEqualityExpression();

    while (matchLexeme("&&")) {
        parseEqualityExpression();
    }
}

// بررسی عبارت‌های برابری و نابرابری
void parser::parseEqualityExpression() {

    parseRelationalExpression();

    while (matchLexeme("==") || matchLexeme("!=")) {
        parseRelationalExpression();
    }
}

// بررسی عبارت‌های مقایسه‌ای
void parser::parseRelationalExpression() {

    parseAdditiveExpression();

    while (matchLexeme("<")  ||
           matchLexeme("<=") ||
           matchLexeme(">")  ||
           matchLexeme(">=")) {

        parseAdditiveExpression();
    }
}

// بررسی عبارت‌های جمع و تفریق
void parser::parseAdditiveExpression() {

    parseMultiplicativeExpression();

    while (matchLexeme("+") || matchLexeme("-")) {
        parseMultiplicativeExpression();
    }
}

// بررسی عبارت‌های ضرب، تقسیم و باقی‌مانده
void parser::parseMultiplicativeExpression() {

    parsePowerExpression();

    while (matchLexeme("*") ||
           matchLexeme("/") ||
           matchLexeme("%")) {

        parsePowerExpression();
    }
}

// بررسی عبارت توان
void parser::parsePowerExpression() {

    parseUnaryExpression();

    if (matchLexeme("^")) {
        parsePowerExpression();
    }
}

// بررسی عبارت‌های یکانی
void parser::parseUnaryExpression() {

    if (matchLexeme("!") || matchLexeme("-")) {
        parseUnaryExpression();
    }
    else {
        parsePostfixExpression();
    }
}

// بررسی عبارت‌های پسوندی
void parser::parsePostfixExpression() {

    parsePostfixBase();

    while (matchLexeme("++") || matchLexeme("--")) {
        // عملگر پسوندی مصرف می‌شود
    }
}


// بررسی دسترسی به آرایه و فراخوانی تابع
void parser::parsePostfixBase() {

    parsePrimaryExpression();

    while (true) {

        if (matchLexeme("[")) {

            parseExpression();

            if (!matchLexeme("]")) {
                report_error("Expected ']' after array index");
                throw std::runtime_error("Expected ']' after array index");
            }
        }

        else if (matchLexeme("(")) {

            if (!checkLexeme(")")) {
                parseArgumentList();
            }

            if (!matchLexeme(")")) {
                report_error("Expected ')' after function arguments");
                throw std::runtime_error("Expected ')' after function arguments");
            }
        }

        else {
            break;
        }
    }
}

// بررسی عبارت‌های اصلی
// بررسی عبارت‌های اصلی
void parser::parsePrimaryExpression() {

    if (match(Token_type::IDENTIFIER)) {
        return;
    }

    if (match(Token_type::INTEGER_LITERAL)) {
        return;
    }

    if (match(Token_type::STRING_LITERAL)) {
        return;
    }

    if (match(Token_type::CHARACTER_LITERAL)) {
        return;
    }

    if (match(Token_type::BOOLEAN_LITERAL)) {
        return;
    }

    if (matchLexeme("(")) {

        parseExpression();

        if (!matchLexeme(")")) {
            report_error("Expected ')' after expression");
            throw std::runtime_error("Expected ')' after expression");
        }

        return;
    }

    report_error("Expected a primary expression");
    throw std::runtime_error("Expected a primary expression");
}
// بررسی فهرست آرگومان‌های تابع
void parser::parseArgumentList() {

    parseExpression();

    while (matchLexeme(",")) {
        parseExpression();
    }
}