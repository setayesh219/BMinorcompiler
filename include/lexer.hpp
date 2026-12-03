
#ifndef LEXER_HPP
#define LEXER_HPP

#include <cstddef>
#include <string>
#include <vector>
#include "token.hpp"

class lexer {
private:
    std::string source;
    std::string filename;

    std::size_t position;
    int line;
    int column;

    // بررسی رسیدن به انتهای کد
    bool IsAtEnd() const;

    // خواندن کاراکتر فعلی بدون جلو رفتن
    char peek() const;

    // خواندن کاراکتر فعلی و حرکت به کاراکتر بعدی
    char advance();

    // رد کردن فاصله‌ها و خطوط خالی
    void SkipWhiteSpace();

    // تشخیص شناسه‌ها و کلمات کلیدی
    Token scanIdentifier();

    // تشخیص اعداد صحیح
    Token scanNumber();

    // تشخیص رشته‌های متنی
    Token scanString();

    // تشخیص کاراکترهای تکی
    Token scanCharacter();

    // تشخیص عملگرها و جداکننده‌ها
    Token scanDelimiterOrOperator();

    // بررسی معتبر بودن Escape Sequence
    bool IsValidEscape(char c) const;

public:
    // سازنده Lexer
    lexer(std::string source, std::string filename);

    // دریافت توکن بعدی
    Token getNextToken();

    // تبدیل کل ورودی به مجموعه‌ای از توکن‌ها
    std::vector<Token> tokenize();
};

#endif
