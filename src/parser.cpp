#include "parser.hpp"
#include <iostream>
#include<stdexcept>

parser::parser(std::vector<Token> tokens):
tokens(tokens), position(0){}

bool parser::isAtEnd(){
    return position >= static_cast<int>(tokens.size());
}

Token parser::currentToken(){
    if(isAtEnd()){
        throw std::runtime_error("unexpected end of input: "); //خطای زمان اجرا
    }
    return tokens[position];
}

Token parser::advance(){
    if(!isAtEnd()){
        position++;
    }

    return tokens[position - 1];
}

#include "parser.hpp"
#include <iostream>
#include <stdexcept>

parser::parser(std::vector<Token> tokens)
    : tokens(tokens), position(0) {}

bool parser::isAtEnd() {
    return position >= static_cast<int>(tokens.size());
}

Token parser::currentToken() {
    if (isAtEnd()) {
        throw std::runtime_error("Unexpected end of input");
    }

    return tokens[position];
}

Token parser::advance() {
    if (isAtEnd()) {
        throw std::runtime_error("Cannot advance past end of input");
    }

    return tokens[position++];
}

bool parser::check(Token_type type) {
    if (isAtEnd()) {
        return false;
    }

    return currentToken().type == type;
}

bool parser::match(Token_type type) {
    if (check(type)) {
        advance();
        return true;
    }

    return false;
}

Token parser::consume(Token_type type, std::string ErrorMessage) {
    if (check(type)) {
        return advance();
    }

    report_error(ErrorMessage);
    throw std::runtime_error(ErrorMessage);
}

void parser::report_error(std::string Message) {
    if (!isAtEnd()) {
        Token token = currentToken();

        std::cerr << "Syntax Error: " << Message
                  << " at Line: " << token.line
                  << ", Column: " << token.column
                  << std::endl;
    }
    else {
        std::cerr << "Syntax Error: " << Message
                  << " at the end of input"
                  << std::endl;
    }
}

void parser::parserProgram() {
    while (!isAtEnd()) {
        advance();
    }
}

bool parser::check(Token_type type){
    if(isAtEnd()){
        return false;
    }
    return currentToken().type == type;
}

bool parser::match(Token_type type){
    if(check(type)){
        advance();
        return true;
    }
    return false;
}

Token parser::consume(Token_type type, std::string ErrorMessage){
    if(check(type)){
        return advance();
    }
    report_error(ErrorMessage);
    throw std::runtime_error(ErrorMessage);

}

void parser::report_error(std::string Message){
    if(!isAtEnd()){
        Token token = currentToken();

        std::cerr << "syntax Error: "<< Message
        <<"at Line: "<< token.line
        <<",column: "<< token.column
        <<std::endl;
    }

    else{
        std::cerr<< "syntax Error: "<< Message
        <<"at the end input" << std::endl;
    }
}

void parser::parserProgram(){
    while(!isAtEnd()){
        advance();
    }
}