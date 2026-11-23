
#include "lexer.hpp"
#include <cctype>

// سازنده کلاس
lexer::lexer(std::string source, std::string filename)
    : source(source),
      filename(filename),
      position(0),
      line(1),
      column(1) {}

// بررسی رسیدن به انتهای ورودی
bool lexer::IsAtEnd() const {
    return position >= static_cast<int>(source.length());
}

// مشاهده کاراکتر فعلی بدون حرکت
char lexer::peek() const {
    if (IsAtEnd()) {
        return '\0';
    }

    return source[position];
}

// خواندن کاراکتر فعلی و حرکت به موقعیت بعدی
char lexer::advance() {
    if (IsAtEnd()) {
        return '\0';
    }

    char current = source[position];
    position++;

    if (current == '\n') {
        line++;
        column = 1;
    }
    else {
        column++;
    }

    return current;
}

// رد کردن فاصله‌ها و کاراکترهای فضای خالی
void lexer::SkipWhiteSpace() {
    while (!IsAtEnd()) {
        char current = peek();

        if (current == ' ' || current == '\t' ||
            current == '\n' || current == '\r') {
            advance();
        }
        else {
            break;
        }
    }
}

// بررسی معتبر بودن Escape Sequence
bool lexer::IsValidEscape(char c) const {
    return c == 'n' || c == 't' ||
           c == 'r' || c == '\\' ||
           c == '"' || c == '\'' ||
           c == '0';
}

// تشخیص شناسه‌ها و کلمات کلیدی
Token lexer::scanIdentifier() {
    int start = position;
    int startline = line;
    int startcolumn = column;

    while (!IsAtEnd()) {
        char c = peek();

        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
            advance();
        }
        else {
            break;
        }
    }

    std::string lexeme = source.substr(start, position - start);

    // تشخیص مقادیر بولی
    if (lexeme == "true" || lexeme == "false") {
        return Token(Token_type::BOOLEAN_LITERAL,
                     lexeme, filename, startline, startcolumn);
    }

    Token_type type = Token_type::IDENTIFIER;

    // تشخیص کلمات کلیدی
    if (lexeme == "integer" ||
        lexeme == "string" ||
        lexeme == "boolean" ||
        lexeme == "for" ||
        lexeme == "if" ||
        lexeme == "array" ||
        lexeme == "else" ||
        lexeme == "function" ||
        lexeme == "char" ||
        lexeme == "while" ||
        lexeme == "void" ||
        lexeme == "print" ||
        lexeme == "return") {

        type = Token_type::KEYWORD;
    }

    return Token(type, lexeme, filename, startline, startcolumn);
}

// تشخیص اعداد صحیح
Token lexer::scanNumber() {
    int start = position;
    int startline = line;
    int startcolumn = column;

    while (!IsAtEnd() &&
           std::isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }

    std::string lexeme = source.substr(start, position - start);

    return Token(Token_type::INTEGER_LITERAL,
                 lexeme, filename, startline, startcolumn);
}

// تشخیص رشته‌های متنی
Token lexer::scanString() {
    int start = position;
    int startline = line;
    int startcolumn = column;

    bool valid = true;

    // عبور از کوتیشن ابتدایی
    advance();

    while (!IsAtEnd()) {
        char c = advance();

        // بررسی Escape Sequence
        if (c == '\\') {
            if (IsAtEnd()) {
                valid = false;
                break;
            }

            char escape = advance();

            if (!IsValidEscape(escape)) {
                valid = false;
            }

            continue;
        }

        // رسیدن به کوتیشن پایانی
        if (c == '"') {
            std::string lexeme = source.substr(start, position - start);

            Token_type type = valid
                ? Token_type::STRING_LITERAL
                : Token_type::INVALID;

            return Token(type, lexeme, filename,
                         startline, startcolumn);
        }

        // رشته نباید شامل خط جدید باشد
        if (c == '\n' || c == '\r') {
            valid = false;
            break;
        }
    }

    std::string lexeme = source.substr(start, position - start);

    return Token(Token_type::INVALID,
                 lexeme, filename, startline, startcolumn);
}

// تشخیص کاراکترهای تکی
Token lexer::scanCharacter() {
    int start = position;
    int startline = line;
    int startcolumn = column;

    bool valid = true;

    // عبور از کوتیشن ابتدایی
    advance();

    if (IsAtEnd()) {
        return Token(Token_type::INVALID,
                     source.substr(start, position - start),
                     filename, startline, startcolumn);
    }

    char c = advance();

    // بررسی Escape Sequence
    if (c == '\\') {
        if (IsAtEnd()) {
            valid = false;
        }
        else {
            char escape = advance();

            if (!IsValidEscape(escape)) {
                valid = false;
            }
        }
    }
    else if (c == '\'' || c == '\n' || c == '\r') {
        valid = false;
    }

    // بررسی کوتیشن پایانی
    if (!IsAtEnd() && peek() == '\'') {
        advance();
    }
    else {
        valid = false;

        // مصرف باقی‌مانده کاراکتر نامعتبر تا کوتیشن یا خط جدید
        while (!IsAtEnd() && peek() != '\'' &&
               peek() != '\n' && peek() != '\r') {
            advance();
        }

        if (!IsAtEnd() && peek() == '\'') {
            advance();
        }
    }

    std::string lexeme = source.substr(start, position - start);

    Token_type type = valid
        ? Token_type::CHARACTER_LITERAL
        : Token_type::INVALID;

    return Token(type, lexeme, filename,
                 startline, startcolumn);
}

// تشخیص جداکننده‌ها و عملگرها
Token lexer::scanDelimiterOrOperator() {
    int start = position;
    int startline = line;
    int startcolumn = column;

    char c = advance();

    Token_type type = Token_type::INVALID;

    // بررسی جداکننده‌ها
    if (c == '(' || c == ')' ||
        c == '{' || c == '}' ||
        c == '[' || c == ']' ||
        c == ',' || c == ';' ||
        c == ':') {

        type = Token_type::DELIMITER;
    }

    // بررسی عملگرها
    else if (c == '+' || c == '-' ||
             c == '*' || c == '/' ||
             c == '%' || c == '=' ||
             c == '!' || c == '<' ||
             c == '>' || c == '&' ||
             c == '|') {

        type = Token_type::OPERATOR;

        if (!IsAtEnd()) {
            char next = peek();

            // عملگرهای دوکاراکتری معتبر
            if ((c == '=' && next == '=') ||
                (c == '!' && next == '=') ||
                (c == '<' && next == '=') ||
                (c == '>' && next == '=') ||
                (c == '&' && next == '&') ||
                (c == '|' && next == '|')) {

                advance();
            }
        }

        // عملگرهای تک‌کاراکتری نامعتبر
        if ((c == '!' || c == '&' || c == '|') &&
            position == start + 1) {

            type = Token_type::INVALID;
        }
    }

    std::string lexeme = source.substr(start, position - start);

    return Token(type, lexeme, filename,
                 startline, startcolumn);
}

// دریافت توکن بعدی
Token lexer::getNextToken() {
    SkipWhiteSpace();

    int startline = line;
    int startcolumn = column;

    if (IsAtEnd()) {
        return Token(Token_type::END_OF_FILE, "",
                     filename, startline, startcolumn);
    }

    char c = peek();

    // شناسه یا کلمه کلیدی
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        return scanIdentifier();
    }

    // عدد صحیح
    if (std::isdigit(static_cast<unsigned char>(c))) {
        return scanNumber();
    }

    // رشته متنی
    if (c == '"') {
        return scanString();
    }

    // کاراکتر تکی
    if (c == '\'') {
        return scanCharacter();
    }

    // عملگر یا جداکننده
    return scanDelimiterOrOperator();
}

// تبدیل کل ورودی به مجموعه‌ای از توکن‌ها
std::vector<Token> lexer::tokenize() {
    std::vector<Token> tokens;

    while (true) {
        Token token = getNextToken();

        if (token.type == Token_type::END_OF_FILE) {
            break;
        }

        tokens.push_back(token);
    }

    return tokens;
}
