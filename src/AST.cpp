#include "AST.hpp"

#include <stdexcept>
#include <utility>

ASTNode::ASTNode(int line, int column)
    : line(line), column(column), type("") {}


Program::Program(int line, int column)
    : ASTNode(line, column) {}

void Program::addDeclaration(DeclPtr declaration) {
    if (!declaration) {
        throw std::invalid_argument("Cannot add a null declaration to Program");
    }
    declarations.push_back(std::move(declaration));
}

Parameter::Parameter(std::string name, std::string declaredType,
                     int line, int column)
    : ASTNode(line, column),
      name(std::move(name)),
      declaredType(std::move(declaredType)) {}

VarDecl::VarDecl(std::string name, std::string declaredType,
                 ExprPtr initializer, int line, int column)
    : Decl(line, column),
      name(std::move(name)),
      declaredType(std::move(declaredType)),
      initializer(std::move(initializer)) {}

FuncDecl::FuncDecl(std::string name, std::string returnType,
                   std::vector<Parameter> parameters,
                   std::unique_ptr<BlockStmt> body, int line, int column)
    : Decl(line, column),
      name(std::move(name)),
      returnType(std::move(returnType)),
      parameters(std::move(parameters)),
      body(std::move(body)) {}

// Statements

FuncDecl::~FuncDecl() = default;

BlockStmt::BlockStmt(int line, int column)
    : Stmt(line, column) {}

void BlockStmt::addItem(std::unique_ptr<ASTNode> item) {
    if (!item) {
        throw std::invalid_argument("Cannot add a null item to BlockStmt");
    }
    items.push_back(std::move(item));
}

ExprStmt::ExprStmt(ExprPtr expression, int line, int column)
    : Stmt(line, column), expression(std::move(expression)) {}

ReturnStmt::ReturnStmt(ExprPtr expression, int line, int column)
    : Stmt(line, column), expression(std::move(expression)) {}

PrintStmt::PrintStmt(std::vector<ExprPtr> expressions, int line, int column)
    : Stmt(line, column), expressions(std::move(expressions)) {}

IfStmt::IfStmt(ExprPtr condition, StmtPtr thenBranch, StmtPtr elseBranch,
               int line, int column)
    : Stmt(line, column),
      condition(std::move(condition)),
      thenBranch(std::move(thenBranch)),
      elseBranch(std::move(elseBranch)) {}

ForStmt::ForStmt(ExprPtr initialization, ExprPtr condition, ExprPtr update,
                 StmtPtr body, int line, int column)
    : Stmt(line, column),
      initialization(std::move(initialization)),
      condition(std::move(condition)),
      update(std::move(update)),
      body(std::move(body)) {}

// Expressions

IdentifierExpr::IdentifierExpr(std::string name, int line, int column)
    : Expr(line, column), name(std::move(name)) {}

IntegerLiteral::IntegerLiteral(std::string value, int line, int column)
    : Expr(line, column), value(std::move(value)) {}

StringLiteral::StringLiteral(std::string value, int line, int column)
    : Expr(line, column), value(std::move(value)) {}

CharacterLiteral::CharacterLiteral(std::string value, int line, int column)
    : Expr(line, column), value(std::move(value)) {}

BooleanLiteral::BooleanLiteral(bool value, int line, int column)
    : Expr(line, column), value(value) {}

BinaryExpr::BinaryExpr(ExprPtr left, std::string op, ExprPtr right,
                       int line, int column)
    : Expr(line, column),
      left(std::move(left)),
      op(std::move(op)),
      right(std::move(right)) {}

UnaryExpr::UnaryExpr(std::string op, ExprPtr operand, int line, int column)
    : Expr(line, column),
      op(std::move(op)),
      operand(std::move(operand)) {}

AssignmentExpr::AssignmentExpr(ExprPtr target, ExprPtr value,
                               int line, int column)
    : Expr(line, column),
      target(std::move(target)),
      value(std::move(value)) {}

CallExpr::CallExpr(ExprPtr callee, std::vector<ExprPtr> arguments,
                   int line, int column)
    : Expr(line, column),
      callee(std::move(callee)),
      arguments(std::move(arguments)) {}

IndexExpr::IndexExpr(ExprPtr array, ExprPtr index, int line, int column)
    : Expr(line, column),
      array(std::move(array)),
      index(std::move(index)) {}

PostfixExpr::PostfixExpr(ExprPtr operand, std::string op,
                         int line, int column)
    : Expr(line, column),
      operand(std::move(operand)),
      op(std::move(op)) {}

GroupExpr::GroupExpr(ExprPtr expression, int line, int column)
    : Expr(line, column), expression(std::move(expression)) {}

ArrayInitializerExpr::ArrayInitializerExpr(std::vector<ExprPtr> elements,
                                           int line, int column)
    : Expr(line, column), elements(std::move(elements)) {}
