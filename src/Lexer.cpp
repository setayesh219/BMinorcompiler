#include "lexer.hpp"
#include <cctype>

lexer::lexer(std::string source, std::string filename)
:source(source),
filename(filename),
position(0),
line(1),
column(1){}

bool lexer::IsAtEnd() const{
    return position >= source.length(); //بررسی پایان ورودی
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
        
        if(current == ' ' || current == '\t' || current == '\n' || current == '\r'){
            advance();
        }
        
        else{ 
            break;
        }
    }
}

Token lexer::scanIdentifier(){
    int start;

}