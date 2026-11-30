#include "highlighter.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <utility>
#include <vector>

namespace {

enum class Category {
    Keyword,
    TypeName,
    Identifier,
    FunctionName,
    IntegerLiteral,
    TextLiteral,
    BooleanLiteral,
    Operator,
    Comment,
    Invalid
};

using Position = std::pair<int, int>;

struct Span {
    std::size_t start;
    std::size_t end;
    Category category;
};

bool isTypeName(const std::string& text) {
    return text == "integer" || text == "string" ||
           text == "boolean" || text == "char" ||
           text == "void" || text == "array";
}

std::vector<std::size_t> makeLineStarts(const std::string& source) {
    std::vector<std::size_t> starts(1, 0);

    for (std::size_t i = 0; i < source.size(); ++i) {
        if (source[i] == '\n') {
            starts.push_back(i + 1);
        }
    }

    return starts;
}

bool getOffset(const Token& token,
               const std::string& source,
               const std::vector<std::size_t>& lineStarts,
               std::size_t& offset) {
    if (token.line < 1 || token.column < 1 ||
        static_cast<std::size_t>(token.line) > lineStarts.size()) {
        return false;
    }

    offset = lineStarts[static_cast<std::size_t>(token.line - 1)] +
             static_cast<std::size_t>(token.column - 1);

    if (offset > source.size() || token.lexeme.size() > source.size() - offset) {
        return false;
    }

    // Check the position against the original source to avoid coloring
    // the wrong characters if a token position is inconsistent.
    return source.compare(offset, token.lexeme.size(), token.lexeme) == 0;
}

Category categoryOf(const Token& token,
                    const std::map<Position, bool>& functionNames) {
    switch (token.type) {
        case Token_type::KEYWORD:
            return isTypeName(token.lexeme)
                ? Category::TypeName : Category::Keyword;
        case Token_type::IDENTIFIER:
            return functionNames.find(Position(token.line, token.column)) !=
                   functionNames.end()
                ? Category::FunctionName : Category::Identifier;
        case Token_type::INTEGER_LITERAL:
            return Category::IntegerLiteral;
        case Token_type::STRING_LITERAL:
        case Token_type::CHARACTER_LITERAL:
            return Category::TextLiteral;
        case Token_type::BOOLEAN_LITERAL:
            return Category::BooleanLiteral;
        case Token_type::OPERATOR:
            return Category::Operator;
        case Token_type::INVALID:
            return Category::Invalid;
        case Token_type::DELIMITER:
        case Token_type::END_OF_FILE:
            return Category::Identifier; // Not styled by the renderer.
    }

    return Category::Identifier;
}

void markFunctionName(const ASTNode* node,
                      std::map<Position, bool>& functionNames) {
    if (node != nullptr) {
        functionNames[Position(node->line, node->column)] = true;
    }
}

const Expr* unwrapGroups(const Expr* expression) {
    const Expr* current = expression;

    while (const GroupExpr* group = dynamic_cast<const GroupExpr*>(current)) {
        current = group->expression.get();
    }

    return current;
}

void visitExpression(const Expr* expression,
                     std::map<Position, bool>& functionNames);
void visitStatement(const Stmt* statement,
                    std::map<Position, bool>& functionNames);
void visitNode(const ASTNode* node,
               std::map<Position, bool>& functionNames);

void visitExpression(const Expr* expression,
                     std::map<Position, bool>& functionNames) {
    if (expression == nullptr) {
        return;
    }

    if (const BinaryExpr* node = dynamic_cast<const BinaryExpr*>(expression)) {
        visitExpression(node->left.get(), functionNames);
        visitExpression(node->right.get(), functionNames);
    }
    else if (const UnaryExpr* node = dynamic_cast<const UnaryExpr*>(expression)) {
        visitExpression(node->operand.get(), functionNames);
    }
    else if (const AssignmentExpr* node = dynamic_cast<const AssignmentExpr*>(expression)) {
        visitExpression(node->target.get(), functionNames);
        visitExpression(node->value.get(), functionNames);
    }
    else if (const CallExpr* node = dynamic_cast<const CallExpr*>(expression)) {
        const Expr* callee = unwrapGroups(node->callee.get());
        if (const IdentifierExpr* identifier =
                dynamic_cast<const IdentifierExpr*>(callee)) {
            markFunctionName(identifier, functionNames);
        }

        visitExpression(node->callee.get(), functionNames);
        for (const auto& argument : node->arguments) {
            visitExpression(argument.get(), functionNames);
        }
    }
    else if (const IndexExpr* node = dynamic_cast<const IndexExpr*>(expression)) {
        visitExpression(node->array.get(), functionNames);
        visitExpression(node->index.get(), functionNames);
    }
    else if (const PostfixExpr* node = dynamic_cast<const PostfixExpr*>(expression)) {
        visitExpression(node->operand.get(), functionNames);
    }
    else if (const GroupExpr* node = dynamic_cast<const GroupExpr*>(expression)) {
        visitExpression(node->expression.get(), functionNames);
    }
    else if (const ArrayInitializerExpr* node =
                 dynamic_cast<const ArrayInitializerExpr*>(expression)) {
        for (const auto& element : node->elements) {
            visitExpression(element.get(), functionNames);
        }
    }
}

void visitStatement(const Stmt* statement,
                    std::map<Position, bool>& functionNames) {
    if (statement == nullptr) {
        return;
    }

    if (const BlockStmt* node = dynamic_cast<const BlockStmt*>(statement)) {
        for (const auto& item : node->items) {
            visitNode(item.get(), functionNames);
        }
    }
    else if (const ExprStmt* node = dynamic_cast<const ExprStmt*>(statement)) {
        visitExpression(node->expression.get(), functionNames);
    }
    else if (const ReturnStmt* node = dynamic_cast<const ReturnStmt*>(statement)) {
        visitExpression(node->expression.get(), functionNames);
    }
    else if (const PrintStmt* node = dynamic_cast<const PrintStmt*>(statement)) {
        for (const auto& expression : node->expressions) {
            visitExpression(expression.get(), functionNames);
        }
    }
    else if (const IfStmt* node = dynamic_cast<const IfStmt*>(statement)) {
        visitExpression(node->condition.get(), functionNames);
        visitStatement(node->thenBranch.get(), functionNames);
        visitStatement(node->elseBranch.get(), functionNames);
    }
    else if (const ForStmt* node = dynamic_cast<const ForStmt*>(statement)) {
        visitExpression(node->initialization.get(), functionNames);
        visitExpression(node->condition.get(), functionNames);
        visitExpression(node->update.get(), functionNames);
        visitStatement(node->body.get(), functionNames);
    }
}

void visitNode(const ASTNode* node,
               std::map<Position, bool>& functionNames) {
    if (node == nullptr) {
        return;
    }

    if (const Program* program = dynamic_cast<const Program*>(node)) {
        for (const auto& declaration : program->declarations) {
            visitNode(declaration.get(), functionNames);
        }
    }
    else if (const FuncDecl* function = dynamic_cast<const FuncDecl*>(node)) {
        // FuncDecl must store the line/column of its name token.
        markFunctionName(function, functionNames);
        visitStatement(function->body.get(), functionNames);
    }
    else if (const VarDecl* variable = dynamic_cast<const VarDecl*>(node)) {
        visitExpression(variable->initializer.get(), functionNames);
    }
    else if (const Stmt* statement = dynamic_cast<const Stmt*>(node)) {
        visitStatement(statement, functionNames);
    }
    else if (const Expr* expression = dynamic_cast<const Expr*>(node)) {
        visitExpression(expression, functionNames);
    }
}

std::map<Position, bool> collectFunctionNames(const Program& program) {
    std::map<Position, bool> result;
    visitNode(&program, result);
    return result;
}

void addTokenSpans(const std::string& source,
                   const std::vector<Token>& tokens,
                   const std::vector<std::size_t>& lineStarts,
                   const std::map<Position, bool>& functionNames,
                   std::vector<Span>& spans) {
    for (const Token& token : tokens) {
        if (token.type == Token_type::END_OF_FILE) {
            continue;
        }

        std::size_t offset = 0;
        if (!getOffset(token, source, lineStarts, offset)) {
            continue;
        }

        spans.push_back(Span{
            offset,
            offset + token.lexeme.size(),
            categoryOf(token, functionNames)
        });
    }
}

// The lexer currently discards comments. This small state-machine scanner
// finds comment ranges without regular expressions and skips quoted literals
// so that // and /* inside strings are not mistaken for comments.
void addCommentSpans(const std::string& source,
                     std::vector<Span>& spans) {
    std::size_t i = 0;

    while (i < source.size()) {
        if (source[i] == '"' || source[i] == '\'') {
            const char quote = source[i++];
            bool escaped = false;

            while (i < source.size()) {
                const char current = source[i++];

                if (escaped) {
                    escaped = false;
                }
                else if (current == '\\') {
                    escaped = true;
                }
                else if (current == quote) {
                    break;
                }
                else if (current == '\n' || current == '\r') {
                    // Match the lexer's rule: quoted literals cannot cross lines.
                    break;
                }
            }
        }
        else if (source[i] == '/' && i + 1 < source.size() &&
                 source[i + 1] == '/') {
            const std::size_t start = i;
            i += 2;
            while (i < source.size() && source[i] != '\n') {
                ++i;
            }
            spans.push_back(Span{start, i, Category::Comment});
        }
        else if (source[i] == '/' && i + 1 < source.size() &&
                 source[i + 1] == '*') {
            const std::size_t start = i;
            i += 2;
            while (i + 1 < source.size() &&
                   !(source[i] == '*' && source[i + 1] == '/')) {
                ++i;
            }
            if (i + 1 < source.size()) {
                i += 2;
            }
            else {
                i = source.size();
            }
            spans.push_back(Span{start, i, Category::Comment});
        }
        else {
            ++i;
        }
    }
}

std::vector<Span> makeSpans(const std::string& source,
                            const std::vector<Token>& tokens,
                            const Program& syntaxTree) {
    const std::vector<std::size_t> lineStarts = makeLineStarts(source);
    const std::map<Position, bool> functionNames =
        collectFunctionNames(syntaxTree);

    std::vector<Span> spans;
    addTokenSpans(source, tokens, lineStarts, functionNames, spans);
    addCommentSpans(source, spans);

    std::sort(spans.begin(), spans.end(),
              [](const Span& left, const Span& right) {
                  return left.start < right.start;
              });

    return spans;
}

const char* ansiCode(Category category) {
    switch (category) {
        case Category::Keyword:       return "\033[1;34m";
        case Category::TypeName:      return "\033[36m";
        case Category::Identifier:    return "\033[37m";
        case Category::FunctionName:  return "\033[33m";
        case Category::IntegerLiteral:return "\033[38;5;208m";
        case Category::TextLiteral:   return "\033[32m";
        case Category::BooleanLiteral:return "\033[38;5;208m";
        case Category::Operator:      return "\033[37m";
        case Category::Comment:       return "\033[2;3;90m";
        case Category::Invalid:       return "\033[4;31m";
    }
    return "";
}

const char* htmlClass(Category category) {
    switch (category) {
        case Category::Keyword:        return "keyword";
        case Category::TypeName:       return "type-name";
        case Category::Identifier:     return "identifier";
        case Category::FunctionName:   return "function-name";
        case Category::IntegerLiteral: return "integer-literal";
        case Category::TextLiteral:    return "text-literal";
        case Category::BooleanLiteral: return "boolean-literal";
        case Category::Operator:       return "operator";
        case Category::Comment:        return "comment";
        case Category::Invalid:        return "invalid";
    }
    return "";
}


std::string escapeHTML(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    for (char c : text) {
        switch (c) {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            case '\'': result += "&#39;"; break;
            default: result += c; break;
        }
    }

    return result;
}

} // namespace

highlighter::highlighter(const std::string& source,
                         const std::vector<Token>& tokens,
                         const Program& syntaxTree)
    : source(source), tokens(tokens), syntaxTree(syntaxTree) {}

std::string highlighter::toANSI() const {
    const std::vector<Span> spans = makeSpans(source, tokens, syntaxTree);
    std::string result;
    std::size_t cursor = 0;

    for (const Span& span : spans) {
        if (span.start < cursor || span.end > source.size()) {
            continue;
        }

        result.append(source, cursor, span.start - cursor);
        result += ansiCode(span.category);
        result.append(source, span.start, span.end - span.start);
        result += "\033[0m";
        cursor = span.end;
    }

    result.append(source, cursor, source.size() - cursor);
    return result;
}

std::string highlighter::toHTML() const {
    const std::vector<Span> spans = makeSpans(source, tokens, syntaxTree);
    std::string result;
    result += "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n";
    result += "<meta charset=\"UTF-8\">\n";
    result += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n";
    result += "<title>B-Minor Syntax Highlighting</title>\n";
    result += "<style>\n";
    result += "body{margin:0;padding:24px;background:#1e1e1e;color:#e6e6e6;}\n";
    result += "pre{white-space:pre;overflow:auto;font:14px/1.6 Consolas,Monaco,monospace;}\n";
    result += ".keyword{color:#4f8dff;font-weight:700;}\n";
    result += ".type-name{color:#4dd0e1;}\n";
    result += ".identifier{color:#e6e6e6;}\n";
    result += ".function-name{color:#f2c94c;}\n";
    result += ".integer-literal,.boolean-literal{color:#ff9f43;}\n";
    result += ".text-literal{color:#79c98b;}\n";
    result += ".operator{color:#c7c7c7;}\n";
    result += ".comment{color:#888;font-style:italic;}\n";
    result += ".invalid{color:#ff4d4d;text-decoration:underline;}\n";
    result += "</style>\n</head>\n<body>\n<pre><code>";

    std::size_t cursor = 0;
    for (const Span& span : spans) {
        if (span.start < cursor || span.end > source.size()) {
            continue;
        }

        result += escapeHTML(source.substr(cursor, span.start - cursor));
        result += "<span class=\"";
        result += htmlClass(span.category);
        result += "\">";
        result += escapeHTML(source.substr(span.start, span.end - span.start));
        result += "</span>";
        cursor = span.end;
    }

    result += escapeHTML(source.substr(cursor));
    result += "</code></pre>\n</body>\n</html>\n";
    return result;
}

bool highlighter::writeHTML(const std::string& outputPath,
                            std::string* errorMessage) const {
    std::ofstream output(outputPath.c_str(), std::ios::out | std::ios::binary);

    if (!output.is_open()) {
        if (errorMessage != nullptr) {
            *errorMessage = "Cannot open HTML output file: " + outputPath;
        }
        return false;
    }

    output << toHTML();
    if (!output.good()) {
        if (errorMessage != nullptr) {
            *errorMessage = "Failed while writing HTML output file: " + outputPath;
        }
        return false;
    }

    return true;
}
