#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "highlighter.hpp"
#include "lexer.hpp"
#include "parser.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Error: No input file provided." << std::endl;
        return 1;
    }

    const std::string filename = argv[1];
    std::ifstream inputFile(filename.c_str());

    if (!inputFile.is_open()) {
        std::cerr << "Error: Cannot open input file: "
                  << filename << std::endl;
        return 1;
    }

    std::stringstream buffer;
    buffer << inputFile.rdbuf();
    const std::string sourceCode = buffer.str();
    inputFile.close();

    try {
        lexer myLexer(sourceCode, filename);
        const std::vector<Token> tokens = myLexer.tokenize();

        std::cout << "Lexical analysis completed successfully."
                  << std::endl;

        parser myParser(tokens);
        std::unique_ptr<Program> syntaxTree = myParser.parserProgram();

        if (myParser.hasErrors()) {
            std::cerr << "Syntax analysis completed with errors. "
                      << "Panic-mode recovery was applied." << std::endl;
        }
        else {
            std::cout << "Syntax analysis and AST construction completed "
                      << "successfully." << std::endl;
        }

        highlighter myHighlighter(sourceCode, tokens, *syntaxTree);

        std::cout << "\n========== ANSI HIGHLIGHTING ==========\n";
        std::cout << myHighlighter.toANSI() << std::endl;

        const std::string htmlFilename = filename + ".html";
        std::string writeError;

        if (myHighlighter.writeHTML(htmlFilename, &writeError)) {
            std::cout << "HTML highlighting saved to: "
                      << htmlFilename << std::endl;
        }
        else {
            std::cerr << "Warning: Could not write HTML output: "
                      << writeError << std::endl;
        }
    }
    catch (const std::runtime_error& error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }

    return 0;
}
