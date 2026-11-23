
#include "lexer.hpp"
#include <cctype>

lexer::lexer(std::string source, std::string filename)
:source(source),
filename(filename),
position(0),
line(1),
column(1){}

bool lexer::IsAtEnd() const{
    return position >= source.length();
}

char lexer::peek() const{
    if(IsAtEnd()){
        return '\0';
    }
    return source[position];
}

char lexer::advance(){
    if(IsAtEnd()){
        return '\0';
    }

    char current = source[position];
    position++;

    if(current == '\n'){
        line++;
        column = 1;
    }
    else{
        column++;
    }
    return current;
}

void lexer::SkipWhiteSpace(){
    while(!IsAtEnd()){
        char current = peek();

        if(current == ' ' || current == '\t' ||
           current == '\n' || current == '\r'){
            advance();
        }
        else{
            break;
        }
    }
}

Token lexer::scanIdentifier(){
    int start = position;
    int startline = line;
    int startcolumn = column;

    while(!IsAtEnd()){
        char c = peek();

        if(std::isalnum(static_cast<unsigned char>(c)) || c == '_'){
            advance();
        }
        else{
            break;
        }
    }

    std::string lexeme = source.substr(start, position-start);

    if(lexeme == "true" || lexeme == "false"){
        return Token(Token_type::BOOLEAN_LITERAL,
                     lexeme, filename, startline, startcolumn);
    }

    Token_type type = Token_type::IDENTIFIER;

    if(lexeme == "integer" ||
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
       lexeme == "return"){

        type = Token_type::KEYWORD;
    }

    return Token(type, lexeme, filename, startline, startcolumn);
}

Token lexer::scanNumber(){
    int start = position;
    int startline = line;
    int startcolumn = column;

    while(!IsAtEnd() &&
          std::isdigit(static_cast<unsigned char>(peek()))){
        advance();
    }

    std::string lexeme = source.substr(start, position-start);

    return Token(Token_type::INTEGER_LITERAL,
                 lexeme, filename, startline, startcolumn);
}

Token lexer::scanString(){
    int start = position;
    int startline = line;
    int startcolumn = column;

    advance();

    while(!IsAtEnd()){
        char c = advance();

        if(c == '\\'){
            if(IsAtEnd()){
                break;
            }

            char escape = advance();

            if(escape != 'n' && escape != 't' &&
               escape != 'r' && escape != '\\' &&
               escape != '"' && escape != '0'){
                break;
            }

            continue;
        }

        if(c == '"'){
            std::string lexeme = source.substr(start, position-start);

            return Token(Token_type::STRING_LITERAL,
                         lexeme, filename, startline, startcolumn);
        }

        if(c == '\n'){
            break;
        }
    }

    std::string lexeme = source.substr(start, position-start);

    return Token(Token_type::INVALID,
                 lexeme, filename, startline, startcolumn);
}

Token lexer::scanCharacter(){
    int start = position;
    int startline = line;
    int startcolumn = column;

    advance();

    if(IsAtEnd()){
        return Token(Token_type::INVALID, "'",
                     filename, startline, startcolumn);
    }

    char c = advance();

    if(c == '\\'){
        if(IsAtEnd()){
            return Token(Token_type::INVALID,
                         source.substr(start, position-start),
                         filename, startline, startcolumn);
        }

        char escape = advance();

        if(escape != 'n' && escape != 't' &&
           escape != 'r' && escape != '\\' &&
           escape != '\'' && escape != '0'){
            return Token(Token_type::INVALID,
                         source.substr(start, position-start),
                         filename, startline, startcolumn);
        }
    }
    else if(c == '\'' || c == '\n'){
        return Token(Token_type::INVALID,
                     source.substr(start, position-start),
                     filename, startline, startcolumn);
    }

    if(IsAtEnd() || peek() != '\''){
        while(!IsAtEnd() && peek() != '\'' && peek() != '\n'){
            advance();
        }

        if(!IsAtEnd() && peek() == '\''){
            advance();
        }

        return Token(Token_type::INVALID,
                     source.substr(start, position-start),
                     filename, startline, startcolumn);
    }

    advance();

    std::string lexeme = source.substr(start, position-start);

    return Token(Token_type::CHARACTER_LITERAL,
                 lexeme, filename, startline, startcolumn);
}

Token lexer::scanDelimiterOrOperator(){
    int start = position;
    int startline = line;
    int startcolumn = column;

    char c = advance();

    Token_type type = Token_type::INVALID;

    // بررسی جداکننده‌ها
    if(c == '(' || c == ')' ||
       c == '{' || c == '}' ||
       c == '[' || c == ']' ||
       c == ',' || c == ';' ||
       c == ':'){

        type = Token_type::DELIMITER;
    }

    // بررسی عملگرها
    else if(c == '+' || c == '-' ||
            c == '*' || c == '/' ||
            c == '%' || c == '=' ||
            c == '!' || c == '<' ||
            c == '>' || c == '&' ||
            c == '|'){

        type = Token_type::OPERATOR;

        if(!IsAtEnd()){
            char next = peek();

            if((c == '=' && next == '=') ||
               (c == '!' && next == '=') ||
               (c == '<' && next == '=') ||
               (c == '>' && next == '=') ||
               (c == '&' && next == '&') ||
               (c == '|' && next == '|')){

                advance();
            }
        }

        // بررسی عملگرهای تک‌کاراکتری نامعتبر
        if((c == '!' || c == '&' || c == '|') &&
           position == start + 1){

            type = Token_type::INVALID;
        }
    }

    std::string lexeme = source.substr(start, position - start);

    return Token(type, lexeme, filename, startline, startcolumn);
}

Token lexer::getNextToken(){
    SkipWhiteSpace();

    int startline = line;
    int startcolumn = column;

    if(IsAtEnd()){
        return Token(Token_type::END_OF_FILE, "",
                     filename, startline, startcolumn);
    }

    char c = peek();

    if(std::isalpha(static_cast<unsigned char>(c)) || c == '_'){
        return scanIdentifier();
    }

    if(std::isdigit(static_cast<unsigned char>(c))){
        return scanNumber();
    }

    if(c == '"'){
        return scanString();
    }

    if(c == '\''){
        return scanCharacter();
    }

    return scanDelimiterOrOperator();
}

std::vector<Token> lexer::tokenize(){
    std::vector<Token> tokens;

    while(true){
        Token token = getNextToken();

        if(token.type == Token_type::END_OF_FILE){
            break;
        }

        tokens.push_back(token);
    }

    return tokens;
}
