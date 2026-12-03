#include "token.hpp"

#include <utility>

Token::Token(Token_type tokenType,
             std::string tokenLexeme,
             std::string tokenFilename,
             int tokenLine,
             int tokenColumn)
    : type(tokenType),
      filename(std::move(tokenFilename)),
      lexeme(std::move(tokenLexeme)),
      line(tokenLine),
      column(tokenColumn) {}
