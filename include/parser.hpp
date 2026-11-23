#include<string>
#include<vector>
#include "token.hpp"

class parser{
    private:
    std::vector<Token> tokens;

    int position;
    Token currentToken(); //توکن فعلی رو برمیگردونه بدون اینکه پوزیشن رو تغییر بده
    Token advance(); //توکن فعلی رو مصرف میکنه و به توکن بعدی میره
    bool isAtEnd(); //به انتهای لیست توکن‌ها رسیدیم یا نه
    bool check(Token_type type); //آیا نوع توکن فعلی با نوع توکن مورد نظر ما برابره؟
    bool match(Token_type type); //اگه توکن فعلی با نوع توکن مورد نظر برابر باشه یدونه میره جلو
    Token consume(Token_type type, std::string ErrorMessage); //بررسی توکنی که وجودش لازمه مثل سمی کالن

    void report_error(std::string Message); //گزارش خطاهای نحوی

    public:
    parser(std::vector<Token> tokens);

    //void parserProgram();

};