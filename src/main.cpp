#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "error.hpp"
#include "highlighter.hpp"
#include "lexer.hpp"
#include "parser.hpp"

namespace {

void printUsage(const char* executable) {
    std::cerr << "Usage: " << executable
              << " <input-file> [--html <output-file>] [--no-ansi]\n";
}

std::string lexicalMessage(const Token& token) {
    if (!token.lexeme.empty() && token.lexeme[0] == '"') {
        return "Invalid or unterminated string literal";
    }
    if (!token.lexeme.empty() && token.lexeme[0] == '\'') {
        return "Invalid or unterminated character literal";
    }
    if (token.lexeme.compare(0, 2, "/*") == 0) {
        return "Unterminated block comment";
    }
    return "Unrecognized character or invalid token: " + token.lexeme;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 2;
    }

    const std::string inputPath = argv[1];
    std::string htmlPath = inputPath + ".html";
    bool showAnsi = true;

    for (int i = 2; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--no-ansi") {
            showAnsi = false;
        } else if (argument == "--html" && i + 1 < argc) {
            htmlPath = argv[++i];
        } else {
            printUsage(argv[0]);
            return 2;
        }
    }

    std::ifstream inputFile(inputPath.c_str(), std::ios::in | std::ios::binary);
    if (!inputFile) {
        std::cerr << "Error: Cannot open input file: " << inputPath << '\n';
        return 2;
    }

    std::ostringstream buffer;
    buffer << inputFile.rdbuf();
    if (inputFile.bad()) {
        std::cerr << "Error: Failed while reading input file: " << inputPath << '\n';
        return 2;
    }
    const std::string sourceCode = buffer.str();

    ErrorReporter errors;
    lexer sourceLexer(sourceCode, inputPath);
    const std::vector<Token> tokens = sourceLexer.tokenize();

    for (const Token& token : tokens) {
        if (token.type == Token_type::INVALID) {
            errors.reportLexicalError(token, lexicalMessage(token));
        }
    }

    parser syntaxParser(tokens, &errors);
    std::unique_ptr<Program> syntaxTree = syntaxParser.parserProgram();

    highlighter syntaxHighlighter(sourceCode, tokens, *syntaxTree);
    if (showAnsi) {
        std::cout << "========== B-MINOR SYNTAX HIGHLIGHTING ==========" << '\n';
        std::cout << syntaxHighlighter.toANSI() << '\n';
    }

    std::string outputError;
    if (!syntaxHighlighter.writeHTML(htmlPath, &outputError)) {
        errors.reportInputOutputError(htmlPath, outputError);
    } else {
        std::cout << "HTML output written to: " << htmlPath << '\n';
    }

    if (errors.hasErrors()) {
        std::cerr << "\nCompilation front-end reported "
                  << errors.count() << " error(s):\n";
        errors.print(std::cerr);
        return 1;
    }

    std::cout << "Lexical analysis, parsing, and AST construction completed successfully.\n";
    return 0;
}
