#ifndef PARSER_HPP
#define PARSER_HPP

#include <memory>
#include <string>
#include <vector>

#include "AST.hpp"
#include "error.hpp"
#include "token.hpp"

class parser {
private:
    std::vector<Token> tokens;
    std::size_t position;
    std::string functionReturnType;
    bool hadError;
    ErrorReporter* errorReporter;

    // Basic token navigation.
    bool isAtEnd() const;
    const Token& currentToken() const;
    const Token& peekToken(std::size_t distance = 1) const;
    Token advance();
    bool check(Token_type type) const;
    bool match(Token_type type);
    Token consume(Token_type type, const std::string& errorMessage);
    bool checkLexeme(const std::string& lexeme) const;
    bool matchLexeme(const std::string& lexeme);
    Token consumeLexeme(const std::string& lexeme,
                        const std::string& errorMessage);

    // Error reporting.
    void report_error(const std::string& message) const;
    void fail(const std::string& message);
    void synchronize(bool insideBlock);

    // Declarations and statements.
    DeclPtr parseDeclaration();
    DeclPtr parseGlobalVariableDeclaration(const Token& nameToken);
    DeclPtr parseFunctionDeclaration(const Token& nameToken);
    std::vector<Parameter> parseFunctionHeader();
    Parameter parseParameter();
    std::unique_ptr<BlockStmt> parseBlock();
    std::unique_ptr<ASTNode> parseBlockItem();
    std::unique_ptr<VarDecl> parseLocalVariableDeclaration();
    StmtPtr parseStatement();
    StmtPtr parseExpressionStatement();
    StmtPtr parseReturnStatement();
    StmtPtr parsePrintStatement();
    StmtPtr parseIfStatement();
    StmtPtr parseForStatement();

    // Types.
    std::string parseVariableType();
    std::string parseReturnType();
    std::string parseAtomicType();
    std::string parseParameterType();

    // Initializers.
    ExprPtr parseInitializer();
    ExprPtr parseArrayInitializer();

    // Expressions (from lowest to highest precedence).
    ExprPtr parseExpression();
    ExprPtr parseAssignmentExpression();
    ExprPtr parseLogicalOrExpression();
    ExprPtr parseLogicalAndExpression();
    ExprPtr parseEqualityExpression();
    ExprPtr parseRelationalExpression();
    ExprPtr parseAdditiveExpression();
    ExprPtr parseMultiplicativeExpression();
    ExprPtr parsePowerExpression();
    ExprPtr parseUnaryExpression();
    ExprPtr parsePostfixExpression();
    ExprPtr parsePrimaryExpression();
    std::vector<ExprPtr> parseArgumentList();

public:
    explicit parser(const std::vector<Token>& tokens,
                    ErrorReporter* errorReporter = nullptr);

    // Builds and returns the complete abstract syntax tree.
    std::unique_ptr<Program> parserProgram();
    bool hasErrors() const;
};

#endif // PARSER_HPP
