#include "token.hpp"
//پیاده‌سازی توابع مربوط به توکن

Token::Token(Token_type type,
     std::string lexeme,
     std::string filename,
     int line,
     int column):

     type(type),
     lexeme(lexeme),
     filename(filename),
     line(line),
     column(column){}
