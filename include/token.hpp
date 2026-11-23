#include <string>

//تعریف انواع توکن و ساختار توکن

enum class Token_type{
    IDENTIFIER,
    KEYWORD,
    STRING_LITERAL,
    INTEGER_LITERAL,
    BOOLEAN_LITERAL,
    CHARACTER_LITERAL,
    OPERATOR,
    DELIMITER,
    INVALID
};

struct Token{
    Token_type type;
    std::string filename;
    std::string lexeme;
    int line;
    int column;

    Token(Token_type type, std::string lexeme, std::string filename, int line, int column);
};