#ifndef BMINOR_TOKEN_HPP
#define BMINOR_TOKEN_HPP

#include <string>

enum class Token_type {
    IDENTIFIER,
    KEYWORD,
    STRING_LITERAL,
    INTEGER_LITERAL,
    BOOLEAN_LITERAL,
    CHARACTER_LITERAL,
    OPERATOR,
    DELIMITER,
    COMMENT,
    INVALID,
    END_OF_FILE
};

struct Token {
    Token_type type;
    std::string filename;
    std::string lexeme;
    int line;
    int column;

    Token(Token_type type,
          std::string lexeme,
          std::string filename,
          int line,
          int column);
};

#endif // BMINOR_TOKEN_HPP
