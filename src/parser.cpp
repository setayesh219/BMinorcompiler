#include "parser.hpp"

#include <iostream>
#include <stdexcept>
#include <utility>

parser::parser(const std::vector<Token>& inputTokens)
    : tokens(inputTokens), position(0),
      functionReturnType(""), hadError(false) {}

// -----------------------------------------------------------------------------
// Token navigation
// -----------------------------------------------------------------------------

bool parser::isAtEnd() const {
    return position >= tokens.size() ||
           tokens[position].type == Token_type::END_OF_FILE;
}

const Token& parser::currentToken() const {
    if (isAtEnd()) {
        throw std::runtime_error("Unexpected end of input");
    }
    return tokens[position];
}

const Token& parser::peekToken(std::size_t distance) const {
    const std::size_t index = position + distance;
    if (index >= tokens.size()) {
        static const Token endToken(
            Token_type::END_OF_FILE, "", "", 1, 1);
        return endToken;
    }
    return tokens[index];
}

Token parser::advance() {
    if (isAtEnd()) {
        throw std::runtime_error("Cannot advance past end of input");
    }
    return tokens[position++];
}

bool parser::check(Token_type type) const {
    return !isAtEnd() && currentToken().type == type;
}

bool parser::match(Token_type type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

Token parser::consume(Token_type type, const std::string& errorMessage) {
    if (check(type)) {
        return advance();
    }
    fail(errorMessage);
    throw std::runtime_error(errorMessage); // Keeps compilers aware fail() does not return.
}

bool parser::checkLexeme(const std::string& lexeme) const {
    return !isAtEnd() && currentToken().lexeme == lexeme;
}

bool parser::matchLexeme(const std::string& lexeme) {
    if (checkLexeme(lexeme)) {
        advance();
        return true;
    }
    return false;
}

Token parser::consumeLexeme(const std::string& lexeme,
                            const std::string& errorMessage) {
    if (checkLexeme(lexeme)) {
        return advance();
    }
    fail(errorMessage);
    throw std::runtime_error(errorMessage);
}

// -----------------------------------------------------------------------------
// Error reporting
// -----------------------------------------------------------------------------

void parser::report_error(const std::string& message) const {
    if (!isAtEnd()) {
        const Token& token = currentToken();
        std::cerr << "Syntax Error: " << message
                  << " at Line: " << token.line
                  << ", Column: " << token.column << std::endl;
    }
    else {
        std::cerr << "Syntax Error: " << message
                  << " at the end of input" << std::endl;
    }
}

void parser::fail(const std::string& message) {
    hadError = true;
    report_error(message);
    throw std::runtime_error(message);
}

// Panic-mode recovery. In a block, leave '}' and statement starters
// untouched so the surrounding parser can continue from that boundary.
// At the top level, also stop before the next likely declaration.
void parser::synchronize(bool insideBlock) {
    while (!isAtEnd()) {
        if (insideBlock && checkLexeme("}")) {
            return;
        }

        if (checkLexeme("if") || checkLexeme("return") ||
            checkLexeme("for") || checkLexeme("print") ||
            checkLexeme("{")) {
            return;
        }

        if (!insideBlock && check(Token_type::IDENTIFIER) &&
            peekToken().lexeme == ":") {
            return;
        }

        const Token skipped = advance();
        if (skipped.lexeme == ";") {
            return;
        }
    }
}

// -----------------------------------------------------------------------------
// Program and declarations
// -----------------------------------------------------------------------------

std::unique_ptr<Program> parser::parserProgram() {
    int firstLine = 1;
    int firstColumn = 1;

    if (!isAtEnd()) {
        firstLine = currentToken().line;
        firstColumn = currentToken().column;
    }

    std::unique_ptr<Program> program(new Program(firstLine, firstColumn));

    while (!isAtEnd()) {
        const std::size_t oldPosition = position;
        try {
            program->addDeclaration(parseDeclaration());
        }
        catch (const std::runtime_error&) {
            synchronize(false);
        }

        // A recovery boundary must not leave the parser stuck on one token.
        if (position == oldPosition && !isAtEnd()) {
            advance();
        }
    }

    return program;
}

bool parser::hasErrors() const {
    return hadError;
}

DeclPtr parser::parseDeclaration() {
    const Token nameToken = consume(
        Token_type::IDENTIFIER, "Expected identifier in declaration");
    consumeLexeme(":", "Expected ':' after identifier");

    if (checkLexeme("function")) {
        return parseFunctionDeclaration(nameToken);
    }

    return parseGlobalVariableDeclaration(nameToken);
}

DeclPtr parser::parseGlobalVariableDeclaration(const Token& nameToken) {
    const std::string declaredType = parseVariableType();
    ExprPtr initializer;

    if (matchLexeme("=")) {
        initializer = parseInitializer();
    }

    consumeLexeme(";", "Expected ';' after variable declaration");

    return DeclPtr(new VarDecl(nameToken.lexeme, declaredType,
                               std::move(initializer),
                               nameToken.line, nameToken.column));
}

DeclPtr parser::parseFunctionDeclaration(const Token& nameToken) {
    consume(Token_type::KEYWORD, "Expected 'function' keyword");

    const std::vector<Parameter> parameters = parseFunctionHeader();
    const std::string returnType = functionReturnType; // Set by parseFunctionHeader.
    std::unique_ptr<BlockStmt> body;

    if (matchLexeme(";")) {
        // Function prototype: no body.
    }
    else if (matchLexeme("=")) {
        body = parseBlock();
    }
    else {
        fail("Expected ';' or '=' after function header");
    }

    return DeclPtr(new FuncDecl(nameToken.lexeme, returnType, parameters,
                                std::move(body),
                                nameToken.line, nameToken.column));
}

// -----------------------------------------------------------------------------
// Types and function header
// -----------------------------------------------------------------------------

std::string parser::parseAtomicType() {
    if (checkLexeme("integer") || checkLexeme("string") ||
        checkLexeme("boolean") || checkLexeme("char")) {
        return advance().lexeme;
    }

    fail("Expected an atomic type");
    return "";
}

std::string parser::parseVariableType() {
    if (matchLexeme("array")) {
        consumeLexeme("[", "Expected '[' after array");
        const Token sizeToken = consume(
            Token_type::INTEGER_LITERAL, "Expected array size");
        consumeLexeme("]", "Expected ']' after array size");
        const std::string elementType = parseAtomicType();
        return "array[" + sizeToken.lexeme + "]" + elementType;
    }

    return parseAtomicType();
}

std::string parser::parseReturnType() {
    if (matchLexeme("void")) {
        return "void";
    }
    return parseAtomicType();
}

std::string parser::parseParameterType() {
    if (matchLexeme("array")) {
        consumeLexeme("[", "Expected '[' after array");
        consumeLexeme("]", "Expected ']' in array parameter type");
        return "array[]" + parseAtomicType();
    }
    return parseAtomicType();
}

// This member is intentionally kept local to the parser implementation.
// It carries the return type from the function header to FuncDecl construction.
std::vector<Parameter> parser::parseFunctionHeader() {
    functionReturnType = parseReturnType();
    consumeLexeme("(", "Expected '(' after return type");

    std::vector<Parameter> parameters;
    if (!checkLexeme(")")) {
        parameters.push_back(parseParameter());
        while (matchLexeme(",")) {
            parameters.push_back(parseParameter());
        }
    }

    consumeLexeme(")", "Expected ')' after parameter list");
    return parameters;
}

Parameter parser::parseParameter() {
    const Token nameToken = consume(
        Token_type::IDENTIFIER, "Expected parameter name");
    consumeLexeme(":", "Expected ':' after parameter name");
    const std::string parameterType = parseParameterType();

    return Parameter(nameToken.lexeme, parameterType,
                     nameToken.line, nameToken.column);
}

// -----------------------------------------------------------------------------
// Initializers and blocks
// -----------------------------------------------------------------------------

ExprPtr parser::parseInitializer() {
    if (checkLexeme("{")) {
        return parseArrayInitializer();
    }
    return parseExpression();
}

ExprPtr parser::parseArrayInitializer() {
    const Token openBrace = consumeLexeme(
        "{", "Expected '{' at the beginning of array initializer");

    std::vector<ExprPtr> elements;
    elements.push_back(parseExpression());

    while (matchLexeme(",")) {
        elements.push_back(parseExpression());
    }

    consumeLexeme("}", "Expected '}' after array initializer");

    return ExprPtr(new ArrayInitializerExpr(
        std::move(elements), openBrace.line, openBrace.column));
}

std::unique_ptr<BlockStmt> parser::parseBlock() {
    const Token openBrace = consumeLexeme(
        "{", "Expected '{' at the beginning of block");

    std::unique_ptr<BlockStmt> block(
        new BlockStmt(openBrace.line, openBrace.column));

    while (!checkLexeme("}") && !isAtEnd()) {
        const std::size_t oldPosition = position;
        try {
            block->addItem(parseBlockItem());
        }
        catch (const std::runtime_error&) {
            synchronize(true);
        }

        if (position == oldPosition && !checkLexeme("}") && !isAtEnd()) {
            advance();
        }
    }

    consumeLexeme("}", "Expected '}' after block");
    return block;
}

std::unique_ptr<ASTNode> parser::parseBlockItem() {
    if (check(Token_type::IDENTIFIER) && peekToken().lexeme == ":") {
        return std::unique_ptr<ASTNode>(parseLocalVariableDeclaration().release());
    }

    StmtPtr statement = parseStatement();
    return std::unique_ptr<ASTNode>(statement.release());
}

std::unique_ptr<VarDecl> parser::parseLocalVariableDeclaration() {
    const Token nameToken = consume(
        Token_type::IDENTIFIER, "Expected variable name");
    consumeLexeme(":", "Expected ':' after variable name");

    const std::string declaredType = parseVariableType();
    ExprPtr initializer;

    if (matchLexeme("=")) {
        initializer = parseInitializer();
    }

    consumeLexeme(";", "Expected ';' after variable declaration");

    return std::unique_ptr<VarDecl>(new VarDecl(
        nameToken.lexeme, declaredType, std::move(initializer),
        nameToken.line, nameToken.column));
}

// -----------------------------------------------------------------------------
// Statements
// -----------------------------------------------------------------------------

StmtPtr parser::parseStatement() {
    if (checkLexeme("return")) {
        return parseReturnStatement();
    }
    if (checkLexeme("print")) {
        return parsePrintStatement();
    }
    if (checkLexeme("if")) {
        return parseIfStatement();
    }
    if (checkLexeme("for")) {
        return parseForStatement();
    }
    if (checkLexeme("{")) {
        std::unique_ptr<BlockStmt> block = parseBlock();
        return StmtPtr(block.release());
    }
    return parseExpressionStatement();
}

StmtPtr parser::parseExpressionStatement() {
    ExprPtr expression = parseExpression();
    const int line = expression->line;
    const int column = expression->column;
    consumeLexeme(";", "Expected ';' after expression");

    return StmtPtr(new ExprStmt(std::move(expression), line, column));
}

StmtPtr parser::parseReturnStatement() {
    const Token keyword = consumeLexeme(
        "return", "Expected 'return' keyword");
    ExprPtr expression;

    if (!checkLexeme(";")) {
        expression = parseExpression();
    }

    consumeLexeme(";", "Expected ';' after return statement");
    return StmtPtr(new ReturnStmt(
        std::move(expression), keyword.line, keyword.column));
}

StmtPtr parser::parsePrintStatement() {
    const Token keyword = consumeLexeme(
        "print", "Expected 'print' keyword");
    std::vector<ExprPtr> expressions;
    expressions.push_back(parseExpression());

    while (matchLexeme(",")) {
        expressions.push_back(parseExpression());
    }

    consumeLexeme(";", "Expected ';' after print statement");
    return StmtPtr(new PrintStmt(
        std::move(expressions), keyword.line, keyword.column));
}

StmtPtr parser::parseIfStatement() {
    const Token keyword = consumeLexeme("if", "Expected 'if' keyword");
    consumeLexeme("(", "Expected '(' after if");
    ExprPtr condition = parseExpression();
    consumeLexeme(")", "Expected ')' after if condition");

    StmtPtr thenBranch = parseStatement();
    StmtPtr elseBranch;
    if (matchLexeme("else")) {
        elseBranch = parseStatement();
    }

    return StmtPtr(new IfStmt(
        std::move(condition), std::move(thenBranch), std::move(elseBranch),
        keyword.line, keyword.column));
}

StmtPtr parser::parseForStatement() {
    const Token keyword = consumeLexeme("for", "Expected 'for' keyword");
    consumeLexeme("(", "Expected '(' after for");

    ExprPtr initialization = parseExpression();
    consumeLexeme(";", "Expected ';' after initialization expression");

    ExprPtr condition = parseExpression();
    consumeLexeme(";", "Expected ';' after condition expression");

    ExprPtr update = parseExpression();
    consumeLexeme(")", "Expected ')' after for expressions");

    StmtPtr body = parseStatement();

    return StmtPtr(new ForStmt(
        std::move(initialization), std::move(condition), std::move(update),
        std::move(body), keyword.line, keyword.column));
}

// -----------------------------------------------------------------------------
// Expressions
// -----------------------------------------------------------------------------

ExprPtr parser::parseExpression() {
    return parseAssignmentExpression();
}

ExprPtr parser::parseAssignmentExpression() {
    ExprPtr left = parseLogicalOrExpression();

    if (matchLexeme("=")) {
        ExprPtr right = parseAssignmentExpression();
        const int line = left->line;
        const int column = left->column;
        return ExprPtr(new AssignmentExpr(
            std::move(left), std::move(right), line, column));
    }

    return left;
}

ExprPtr parser::parseLogicalOrExpression() {
    ExprPtr expression = parseLogicalAndExpression();

    while (checkLexeme("||")) {
        const Token op = advance();
        ExprPtr right = parseLogicalAndExpression();
        const int line = expression->line;
        const int column = expression->column;
        expression.reset(new BinaryExpr(
            std::move(expression), op.lexeme, std::move(right), line, column));
    }
    return expression;
}

ExprPtr parser::parseLogicalAndExpression() {
    ExprPtr expression = parseEqualityExpression();

    while (checkLexeme("&&")) {
        const Token op = advance();
        ExprPtr right = parseEqualityExpression();
        const int line = expression->line;
        const int column = expression->column;
        expression.reset(new BinaryExpr(
            std::move(expression), op.lexeme, std::move(right), line, column));
    }
    return expression;
}

ExprPtr parser::parseEqualityExpression() {
    ExprPtr expression = parseRelationalExpression();

    while (checkLexeme("==") || checkLexeme("!=")) {
        const Token op = advance();
        ExprPtr right = parseRelationalExpression();
        const int line = expression->line;
        const int column = expression->column;
        expression.reset(new BinaryExpr(
            std::move(expression), op.lexeme, std::move(right), line, column));
    }
    return expression;
}

ExprPtr parser::parseRelationalExpression() {
    ExprPtr expression = parseAdditiveExpression();

    while (checkLexeme("<") || checkLexeme("<=") ||
           checkLexeme(">") || checkLexeme(">=")) {
        const Token op = advance();
        ExprPtr right = parseAdditiveExpression();
        const int line = expression->line;
        const int column = expression->column;
        expression.reset(new BinaryExpr(
            std::move(expression), op.lexeme, std::move(right), line, column));
    }
    return expression;
}

ExprPtr parser::parseAdditiveExpression() {
    ExprPtr expression = parseMultiplicativeExpression();

    while (checkLexeme("+") || checkLexeme("-")) {
        const Token op = advance();
        ExprPtr right = parseMultiplicativeExpression();
        const int line = expression->line;
        const int column = expression->column;
        expression.reset(new BinaryExpr(
            std::move(expression), op.lexeme, std::move(right), line, column));
    }
    return expression;
}

ExprPtr parser::parseMultiplicativeExpression() {
    ExprPtr expression = parsePowerExpression();

    while (checkLexeme("*") || checkLexeme("/") || checkLexeme("%")) {
        const Token op = advance();
        ExprPtr right = parsePowerExpression();
        const int line = expression->line;
        const int column = expression->column;
        expression.reset(new BinaryExpr(
            std::move(expression), op.lexeme, std::move(right), line, column));
    }
    return expression;
}

ExprPtr parser::parsePowerExpression() {
    ExprPtr left = parseUnaryExpression();

    if (matchLexeme("^")) {
        const int line = left->line;
        const int column = left->column;
        ExprPtr right = parsePowerExpression();
        return ExprPtr(new BinaryExpr(
            std::move(left), "^", std::move(right), line, column));
    }

    return left;
}

ExprPtr parser::parseUnaryExpression() {
    if (checkLexeme("!") || checkLexeme("-")) {
        const Token op = advance();
        ExprPtr operand = parseUnaryExpression();
        return ExprPtr(new UnaryExpr(
            op.lexeme, std::move(operand), op.line, op.column));
    }

    return parsePostfixExpression();
}

ExprPtr parser::parsePostfixExpression() {
    ExprPtr expression = parsePrimaryExpression();

    while (true) {
        if (matchLexeme("[")) {
            ExprPtr index = parseExpression();
            consumeLexeme("]", "Expected ']' after array index");
            const int line = expression->line;
            const int column = expression->column;
            expression.reset(new IndexExpr(
                std::move(expression), std::move(index), line, column));
        }
        else if (matchLexeme("(")) {
            std::vector<ExprPtr> arguments;
            if (!checkLexeme(")")) {
                arguments = parseArgumentList();
            }
            consumeLexeme(")", "Expected ')' after function arguments");
            const int line = expression->line;
            const int column = expression->column;
            expression.reset(new CallExpr(
                std::move(expression), std::move(arguments), line, column));
        }
        else if (checkLexeme("++") || checkLexeme("--")) {
            const Token op = advance();
            const int line = expression->line;
            const int column = expression->column;
            expression.reset(new PostfixExpr(
                std::move(expression), op.lexeme, line, column));
        }
        else {
            break;
        }
    }

    return expression;
}

ExprPtr parser::parsePrimaryExpression() {
    if (check(Token_type::IDENTIFIER)) {
        const Token token = advance();
        return ExprPtr(new IdentifierExpr(
            token.lexeme, token.line, token.column));
    }

    if (check(Token_type::INTEGER_LITERAL)) {
        const Token token = advance();
        return ExprPtr(new IntegerLiteral(
            token.lexeme, token.line, token.column));
    }

    if (check(Token_type::STRING_LITERAL)) {
        const Token token = advance();
        return ExprPtr(new StringLiteral(
            token.lexeme, token.line, token.column));
    }

    if (check(Token_type::CHARACTER_LITERAL)) {
        const Token token = advance();
        return ExprPtr(new CharacterLiteral(
            token.lexeme, token.line, token.column));
    }

    if (check(Token_type::BOOLEAN_LITERAL)) {
        const Token token = advance();
        return ExprPtr(new BooleanLiteral(
            token.lexeme == "true", token.line, token.column));
    }

    if (checkLexeme("(")) {
        const Token openParen = advance();
        ExprPtr expression = parseExpression();
        consumeLexeme(")", "Expected ')' after expression");
        return ExprPtr(new GroupExpr(
            std::move(expression), openParen.line, openParen.column));
    }

    fail("Expected a primary expression");
    return ExprPtr();
}

std::vector<ExprPtr> parser::parseArgumentList() {
    std::vector<ExprPtr> arguments;
    arguments.push_back(parseExpression());

    while (matchLexeme(",")) {
        arguments.push_back(parseExpression());
    }

    return arguments;
}
