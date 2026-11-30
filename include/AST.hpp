#ifndef AST_HPP
#define AST_HPP

#include <memory>
#include <string>
#include <utility>
#include <vector>

// Every AST node stores its source location and a semantic type (empty initially).
class ASTNode {
public:
    int line;
    int column;
    std::string type;
    ASTNode(int line, int column);
    virtual ~ASTNode() = default;
};

class Expr : public ASTNode {
public:
    using ASTNode::ASTNode;
    ~Expr() override = default;
};

class Stmt : public ASTNode {
public:
    using ASTNode::ASTNode;
    ~Stmt() override = default;
};

class Decl : public ASTNode {
public:
    using ASTNode::ASTNode;
    ~Decl() override = default;
};

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using DeclPtr = std::unique_ptr<Decl>;

// Program and declarations
class Program : public ASTNode {
public:
    std::vector<DeclPtr> declarations;

    Program(int line = 1, int column = 1);
    void addDeclaration(DeclPtr declaration);
};

class Parameter : public ASTNode {
public:
    std::string name;
    std::string declaredType;

    Parameter(std::string name, std::string declaredType,
              int line, int column);
};

class VarDecl : public Decl {
public:
    std::string name;
    std::string declaredType;
    ExprPtr initializer;

    VarDecl(std::string name, std::string declaredType,
            ExprPtr initializer, int line, int column);
};

class FuncDecl : public Decl {
public:
    std::string name;
    std::string returnType;
    std::vector<Parameter> parameters;
    std::unique_ptr<class BlockStmt> body; // null for a function prototype

    FuncDecl(std::string name, std::string returnType,
             std::vector<Parameter> parameters,
             std::unique_ptr<BlockStmt> body, int line, int column);
    ~FuncDecl() override;
};

// A block can contain local variable declarations and statements.
class BlockStmt : public Stmt {
public:
    std::vector<std::unique_ptr<ASTNode>> items;

    BlockStmt(int line, int column);
    void addItem(std::unique_ptr<ASTNode> item);
};

// Statements
class ExprStmt : public Stmt {
public:
    ExprPtr expression;

    ExprStmt(ExprPtr expression, int line, int column);
};

class ReturnStmt : public Stmt {
public:
    ExprPtr expression; // null means "return;"

    ReturnStmt(ExprPtr expression, int line, int column);
};

class PrintStmt : public Stmt {
public:
    std::vector<ExprPtr> expressions;

    PrintStmt(std::vector<ExprPtr> expressions, int line, int column);
};

class IfStmt : public Stmt {
public:
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch; // null when there is no else branch

    IfStmt(ExprPtr condition, StmtPtr thenBranch, StmtPtr elseBranch,
           int line, int column);
};

class ForStmt : public Stmt {
public:
    ExprPtr initialization;
    ExprPtr condition;
    ExprPtr update;
    StmtPtr body;

    ForStmt(ExprPtr initialization, ExprPtr condition, ExprPtr update,
            StmtPtr body, int line, int column);
};

// Expressions
class IdentifierExpr : public Expr {
public:
    std::string name;

    IdentifierExpr(std::string name, int line, int column);
};

class IntegerLiteral : public Expr {
public:
    std::string value; // Keep the original spelling from the source.

    IntegerLiteral(std::string value, int line, int column);
};

class StringLiteral : public Expr {
public:
    std::string value;

    StringLiteral(std::string value, int line, int column);
};

class CharacterLiteral : public Expr {
public:
    std::string value;

    CharacterLiteral(std::string value, int line, int column);
};

class BooleanLiteral : public Expr {
public:
    bool value;

    BooleanLiteral(bool value, int line, int column);
};

class BinaryExpr : public Expr {
public:
    ExprPtr left;
    std::string op;
    ExprPtr right;

    BinaryExpr(ExprPtr left, std::string op, ExprPtr right,
               int line, int column);
};

class UnaryExpr : public Expr {
public:
    std::string op;
    ExprPtr operand;

    UnaryExpr(std::string op, ExprPtr operand, int line, int column);
};

class AssignmentExpr : public Expr {
public:
    ExprPtr target;
    ExprPtr value;

    AssignmentExpr(ExprPtr target, ExprPtr value, int line, int column);
};

class CallExpr : public Expr {
public:
    ExprPtr callee;
    std::vector<ExprPtr> arguments;

    CallExpr(ExprPtr callee, std::vector<ExprPtr> arguments,
             int line, int column);
};

class IndexExpr : public Expr {
public:
    ExprPtr array;
    ExprPtr index;

    IndexExpr(ExprPtr array, ExprPtr index, int line, int column);
};

class PostfixExpr : public Expr {
public:
    ExprPtr operand;
    std::string op; // "++" or "--"

    PostfixExpr(ExprPtr operand, std::string op, int line, int column);
};

class GroupExpr : public Expr {
public:
    ExprPtr expression;

    GroupExpr(ExprPtr expression, int line, int column);
};

class ArrayInitializerExpr : public Expr {
public:
    std::vector<ExprPtr> elements;

    ArrayInitializerExpr(std::vector<ExprPtr> elements,
                         int line, int column);
};

#endif // AST_HPP
