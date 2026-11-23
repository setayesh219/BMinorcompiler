
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>

#include "lexer.hpp"
#include "parser.hpp"

int main(int argc, char* argv[]) {

    if (argc < 2) {
        std::cerr << "Error: No input file provided."
                  << std::endl;
        return 1;
    }

    std::string filename = argv[1];

    std::ifstream inputFile(filename);

    if (!inputFile.is_open()) {
        std::cerr << "Error: Cannot open input file."
                  << std::endl;
        return 1;
    }

    std::stringstream buffer;
    buffer << inputFile.rdbuf();

    std::string sourceCode = buffer.str();

    inputFile.close();

    try {
        lexer myLexer(sourceCode, filename);

        std::vector<Token> tokens = myLexer.tokenize();

        std::cout << "Lexical analysis completed successfully."
                  << std::endl;

        parser myParser(tokens);

        myParser.parserProgram();

        std::cout << "Syntax analysis completed successfully."
                  << std::endl;
    }
    catch (const std::runtime_error& error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }

    return 0;
}
