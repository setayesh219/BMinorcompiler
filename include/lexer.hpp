#include <string>
#include <vector>
#include "token.hpp"

//تعریف کلاس lexer
class lexer {
    private:
    std::string source;
    std::string filename;

    int position;
    int line;
    int column;

    bool IsAtEnd() const; //بررسی میکنه به انتهای کد رسیدیم یا نه
    char peek() const; //کاراکتر فعلی رو میخونه بدون اینکه جلو بره 
    char advance(); //کاراکتر فعلی رو میخونه و یدونه جلو میره
    void SkipWhiteSpace(); //فاصله و خطوط خالی رو رد میکنه

    Token scanIdentifier(); //شناسه یا کلمه کلیدی رو تشخیص میده
    Token scanNumber(); //عدد رو تشخیص میده
    Token scanString(); //رشته رو تشخیص میده
    Token scanCharacter(); //کاراکتر رو تشخیص میده
    Token scanDelimiterOrOperator(); //عملگر یا این ; رو تشخیص میده

    public:
    lexer(std::string source, std::string filename);

    Token getNextToken(); //توکن بعدی رو برمیگردونه
    std::vector<Token> tokenize(); //تمام توکن‌های ورودی رو استخراج میکنه
};