#include "lexer.hpp"

#include <cctype>
#include <utility>

lexer::lexer(std::string source, std::string filename)
    : source(std::move(source)),
      filename(std::move(filename)),
      position(0),
      line(1),
      column(1) {}

bool lexer::IsAtEnd() const {
    return position >= source.size();
}

char lexer::peek() const {
    return IsAtEnd() ? '\0' : source[position];
}

char lexer::advance() {
    if (IsAtEnd()) {
        return '\0';
    }

    const char current = source[position++];
    if (current == '\n') {
        ++line;
        column = 1;
    } else {
        ++column;
    }
    return current;
}

void lexer::SkipWhiteSpace() {
    while (!IsAtEnd()) {
        const char current = peek();
        if (current == ' ' || current == '\t' ||
            current == '\n' || current == '\r' || current == '\f') {
            advance();
        } else {
            break;
        }
    }
}

bool lexer::IsValidEscape(char c) const {
    return c == 'n' || c == 't' || c == 'r' ||
           c == '\\' || c == '"' || c == '\'' || c == '0';
}

Token lexer::scanIdentifier() {
    const std::size_t start = position;
    const int startLine = line;
    const int startColumn = column;

    while (!IsAtEnd()) {
        const unsigned char c = static_cast<unsigned char>(peek());
        if (std::isalnum(c) || c == '_') {
            advance();
        } else {
            break;
        }
    }

    const std::string lexeme = source.substr(
        start, position - start);

    if (lexeme == "true" || lexeme == "false") {
        return Token(Token_type::BOOLEAN_LITERAL, lexeme, filename,
                     startLine, startColumn);
    }

    static const char* const keywords[] = {
        "integer", "string", "boolean", "for", "if", "array",
        "else", "function", "char", "void", "print", "return"
    };
    for (const char* keyword : keywords) {
        if (lexeme == keyword) {
            return Token(Token_type::KEYWORD, lexeme, filename,
                         startLine, startColumn);
        }
    }

    return Token(Token_type::IDENTIFIER, lexeme, filename,
                 startLine, startColumn);
}

Token lexer::scanNumber() {
    const std::size_t start = position;
    const int startLine = line;
    const int startColumn = column;

    while (!IsAtEnd() &&
           std::isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }

    return Token(Token_type::INTEGER_LITERAL,
                 source.substr(start, position - start), filename,
                 startLine, startColumn);
}

Token lexer::scanString() {
    const std::size_t start = position;
    const int startLine = line;
    const int startColumn = column;
    bool valid = true;
    advance(); // opening quote

    while (!IsAtEnd()) {
        const char c = advance();
        if (c == '"') {
            return Token(valid ? Token_type::STRING_LITERAL : Token_type::INVALID,
                         source.substr(start, position - start), filename,
                         startLine, startColumn);
        }
        if (c == '\\') {
            if (IsAtEnd() || peek() == '\n' || peek() == '\r') {
                valid = false;
                break;
            }
            const char escaped = advance();
            if (!IsValidEscape(escaped)) {
                valid = false;
            }
            continue;
        }
        if (c == '\n' || c == '\r') {
            valid = false;
            break;
        }
    }

    return Token(Token_type::INVALID,
                 source.substr(start, position - start), filename,
                 startLine, startColumn);
}

Token lexer::scanCharacter() {
    const std::size_t start = position;
    const int startLine = line;
    const int startColumn = column;
    advance(); // opening apostrophe

    if (IsAtEnd() || peek() == '\n' || peek() == '\r') {
        return Token(Token_type::INVALID,
                     source.substr(start, position - start), filename,
                     startLine, startColumn);
    }

    // Empty character literal: consume only its closing apostrophe. This is
    // important because the old implementation swallowed the rest of the line.
    if (peek() == '\'') {
        advance();
        return Token(Token_type::INVALID,
                     source.substr(start, position - start), filename,
                     startLine, startColumn);
    }

    bool valid = true;
    const char value = advance();
    if (value == '\\') {
        if (IsAtEnd() || peek() == '\n' || peek() == '\r') {
            valid = false;
        } else if (!IsValidEscape(advance())) {
            valid = false;
        }
    }

    if (!IsAtEnd() && peek() == '\'') {
        advance();
        return Token(valid ? Token_type::CHARACTER_LITERAL : Token_type::INVALID,
                     source.substr(start, position - start), filename,
                     startLine, startColumn);
    }

    // More than one character before the closing quote is invalid. Recover at
    // the end of this literal, but never cross a newline.
    valid = false;
    while (!IsAtEnd() && peek() != '\'' && peek() != '\n' && peek() != '\r') {
        advance();
    }
    if (!IsAtEnd() && peek() == '\'') {
        advance();
    }

    return Token(valid ? Token_type::CHARACTER_LITERAL : Token_type::INVALID,
                 source.substr(start, position - start), filename,
                 startLine, startColumn);
}

Token lexer::scanDelimiterOrOperator() {
    const std::size_t start = position;
    const int startLine = line;
    const int startColumn = column;
    const char first = advance();

    const std::string one(1, first);
    static const std::string delimiters = "(){}[],;:";
    if (delimiters.find(first) != std::string::npos) {
        return Token(Token_type::DELIMITER, one, filename,
                     startLine, startColumn);
    }

    if (IsAtEnd()) {
        const bool validSingle = std::string("+-*/%=!<>^").find(first) != std::string::npos;
        return Token(validSingle ? Token_type::OPERATOR : Token_type::INVALID,
                     one, filename, startLine, startColumn);
    }

    const char second = peek();
    bool takeSecond = false;
    if ((first == '+' && second == '+') ||
        (first == '-' && second == '-') ||
        (first == '=' && second == '=') ||
        (first == '!' && second == '=') ||
        (first == '<' && second == '=') ||
        (first == '>' && second == '=') ||
        (first == '&' && second == '&') ||
        (first == '|' && second == '|')) {
        takeSecond = true;
    }

    if (takeSecond) {
        advance();
        return Token(Token_type::OPERATOR,
                     source.substr(start, position - start), filename,
                     startLine, startColumn);
    }

    const bool validSingle = std::string("+-*/%=!<>^").find(first) != std::string::npos;
    return Token(validSingle ? Token_type::OPERATOR : Token_type::INVALID,
                 one, filename, startLine, startColumn);
}

Token lexer::getNextToken() {
    while (true) {
        SkipWhiteSpace();

        if (IsAtEnd()) {
            return Token(Token_type::END_OF_FILE, "", filename, line, column);
        }

        // Comments are emitted as tokens for source-preserving highlighting.
        // An unterminated block comment becomes one INVALID token.
        if (peek() == '/' && position + 1 < source.size()) {
            const char next = source[position + 1];
            if (next == '/') {
                const std::size_t start = position;
                const int startLine = line;
                const int startColumn = column;
                advance();
                advance();
                while (!IsAtEnd() && peek() != '\n' && peek() != '\r') {
                    advance();
                }
                return Token(Token_type::COMMENT,
                             source.substr(start, position - start), filename,
                             startLine, startColumn);
            }
            if (next == '*') {
                const std::size_t start = position;
                const int startLine = line;
                const int startColumn = column;
                advance();
                advance();
                bool closed = false;
                while (!IsAtEnd()) {
                    if (peek() == '*' && position + 1 < source.size() &&
                        source[position + 1] == '/') {
                        advance();
                        advance();
                        closed = true;
                        break;
                    }
                    advance();
                }
                return Token(closed ? Token_type::COMMENT : Token_type::INVALID,
                             source.substr(start, position - start), filename,
                             startLine, startColumn);
            }
        }
        break;
    }

    const unsigned char c = static_cast<unsigned char>(peek());
    if (std::isalpha(c) || c == '_') {
        return scanIdentifier();
    }
    if (std::isdigit(c)) {
        return scanNumber();
    }
    if (peek() == '"') {
        return scanString();
    }
    if (peek() == '\'') {
        return scanCharacter();
    }
    return scanDelimiterOrOperator();
}

std::vector<Token> lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        Token token = getNextToken();
        const bool isEnd = token.type == Token_type::END_OF_FILE;
        tokens.push_back(token);
        if (isEnd) {
            break;
        }
    }
    return tokens;
}
