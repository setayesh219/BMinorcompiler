#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "AST.hpp"
#include "error.hpp"
#include "highlighter.hpp"
#include "lexer.hpp"
#include "parser.hpp"

namespace {

struct TestRunner {
    int passed = 0;
    int failed = 0;

    void check(bool condition, const std::string& name) {
        if (condition) {
            ++passed;
            std::cout << "[PASS] " << name << '\n';
        } else {
            ++failed;
            std::cerr << "[FAIL] " << name << '\n';
        }
    }

    int result() const {
        std::cout << "\nSummary: " << passed << " passed, "
                  << failed << " failed.\n";
        return failed == 0 ? 0 : 1;
    }
};

const Token* findLexeme(const std::vector<Token>& tokens,
                        const std::string& lexeme) {
    for (const Token& token : tokens) {
        if (token.lexeme == lexeme) {
            return &token;
        }
    }
    return nullptr;
}

std::size_t countType(const std::vector<Token>& tokens, Token_type type) {
    std::size_t count = 0;
    for (const Token& token : tokens) {
        if (token.type == type) {
            ++count;
        }
    }
    return count;
}

void testTokenAndLexer(TestRunner& runner) {
    {
        lexer scan("integer count = 42; flag = true; name = \"hi\\n\"; c = '\\n';",
                   "tokens.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        const Token* integerKeyword = findLexeme(tokens, "integer");
        const Token* countName = findLexeme(tokens, "count");
        const Token* booleanValue = findLexeme(tokens, "true");
        const Token* stringValue = findLexeme(tokens, "\"hi\\n\"");
        const Token* characterValue = findLexeme(tokens, "'\\n'");
        runner.check(integerKeyword && integerKeyword->type == Token_type::KEYWORD,
                     "Lexer: keywords are distinguished from identifiers");
        runner.check(countName && countName->type == Token_type::IDENTIFIER,
                     "Lexer: identifiers are recognized");
        runner.check(booleanValue && booleanValue->type == Token_type::BOOLEAN_LITERAL,
                     "Lexer: boolean literals are recognized");
        runner.check(stringValue && stringValue->type == Token_type::STRING_LITERAL,
                     "Lexer: escaped string literal is accepted");
        runner.check(characterValue && characterValue->type == Token_type::CHARACTER_LITERAL,
                     "Lexer: escaped character literal is accepted");
        runner.check(!tokens.empty() && tokens.back().type == Token_type::END_OF_FILE,
                     "Lexer: EOF token is emitted");
        runner.check(countType(tokens, Token_type::INVALID) == 0,
                     "Lexer: valid token sample has no invalid tokens");

        lexer prefixScan("integerValue integer", "keyword-priority.bminor");
        const std::vector<Token> prefixTokens = prefixScan.tokenize();
        runner.check(prefixTokens.size() >= 3 &&
                     prefixTokens[0].type == Token_type::IDENTIFIER &&
                     prefixTokens[1].type == Token_type::KEYWORD,
                     "Lexer: keyword matching does not split a longer identifier");
    }

    {
        lexer scan("++ -- ^ == != <= >= && || + - * / % = ! < >", "operators.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        const std::vector<std::string> expected = {
            "++", "--", "^", "==", "!=", "<=", ">=", "&&", "||",
            "+", "-", "*", "/", "%", "=", "!", "<", ">"
        };
        bool correct = true;
        std::size_t index = 0;
        for (const Token& token : tokens) {
            if (token.type == Token_type::END_OF_FILE) {
                break;
            }
            if (index >= expected.size() || token.lexeme != expected[index] ||
                token.type != Token_type::OPERATOR) {
                correct = false;
                break;
            }
            ++index;
        }
        runner.check(correct && index == expected.size(),
                     "Lexer: maximal-munch operators including ++, -- and ^");
    }

    {
        lexer scan("& | @", "invalid-operators.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        runner.check(countType(tokens, Token_type::INVALID) == 3,
                     "Lexer: isolated &, | and unknown characters are rejected");
    }

    {
        lexer scan("x: integer = 1; // line comment\ny: integer = 2; /* block comment */ z: integer = 3;",
                   "comments.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        runner.check(findLexeme(tokens, "x") && findLexeme(tokens, "y") &&
                     findLexeme(tokens, "z") &&
                     countType(tokens, Token_type::COMMENT) == 2 &&
                     countType(tokens, Token_type::INVALID) == 0,
                     "Lexer: line and block comments are retained as COMMENT tokens");
    }

    {
        lexer scan("bad: char = ''; good: integer = 2;", "empty-char.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        const Token* emptyCharacter = findLexeme(tokens, "''");
        const Token* goodName = findLexeme(tokens, "good");
        runner.check(emptyCharacter && emptyCharacter->type == Token_type::INVALID,
                     "Lexer: empty character literal is invalid");
        runner.check(goodName && goodName->type == Token_type::IDENTIFIER,
                     "Lexer: empty character error does not consume following declaration");
    }

    {
        lexer scan("@\nnext: integer = 4;", "positions.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        runner.check(!tokens.empty() && tokens[0].type == Token_type::INVALID &&
                     tokens[0].line == 1 && tokens[0].column == 1,
                     "Lexer: invalid character has precise source position");
        const Token* next = findLexeme(tokens, "next");
        runner.check(next && next->line == 2 && next->column == 1,
                     "Lexer: line and column advance correctly");
    }

    {
        lexer scan("text: string = \"bad\\q\"; charValue: char = 'ab';", "bad-escapes.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        runner.check(countType(tokens, Token_type::INVALID) == 2,
                     "Lexer: invalid string escapes and multi-character chars are rejected");
    }

    {
        lexer scan("\"unterminated\nnext: integer = 5;", "string-error.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        runner.check(countType(tokens, Token_type::INVALID) == 1 &&
                     findLexeme(tokens, "next") != nullptr,
                     "Lexer: unterminated string reports INVALID and resumes next line");
    }

    {
        lexer scan("x: integer = 1; /* never closed", "comment-error.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        runner.check(countType(tokens, Token_type::INVALID) == 1 &&
                     tokens[tokens.size() - 2].lexeme == "/* never closed",
                     "Lexer: unterminated block comment becomes INVALID token");
    }

    {
        lexer scan("a: integer = 1;\nb: integer = 2;", "location.bminor");
        const std::vector<Token> tokens = scan.tokenize();
        const Token* b = findLexeme(tokens, "b");
        runner.check(b && b->line == 2 && b->column == 1 &&
                     b->filename == "location.bminor",
                     "Token: filename, line and column are retained");
    }
}

void testParserAndAst(TestRunner& runner) {
    const std::string source =
        "global: integer = 7;\n"
        "ready: boolean = true;\n"
        "data: array[3]integer = {1, 2, 3};\n"
        "declared: function void(x: integer);\n"
        "factorial: function integer(n: integer) = {\n"
        "    local: integer = n;\n"
        "    if (n <= 1) return 1; else print n;\n"
        "    for (i = 0; i < 3; i++) { local = local + i; }\n"
        "    return factorial(n - 1);\n"
        "}\n";

    lexer scan(source, "parser-valid.bminor");
    const std::vector<Token> tokens = scan.tokenize();
    ErrorReporter errors;
    parser syntax(tokens, &errors);
    std::unique_ptr<Program> program = syntax.parserProgram();

    runner.check(program && !syntax.hasErrors() && !errors.hasErrors(),
                 "Parser: complete valid program parses without errors");
    runner.check(program && program->declarations.size() == 5,
                 "Parser/AST: global variables, array and function declarations are built");

    if (program && program->declarations.size() >= 5) {
        const VarDecl* global = dynamic_cast<const VarDecl*>(program->declarations[0].get());
        const FuncDecl* prototype = dynamic_cast<const FuncDecl*>(program->declarations[3].get());
        const FuncDecl* factorial = dynamic_cast<const FuncDecl*>(program->declarations[4].get());
        runner.check(global && global->name == "global" && global->declaredType == "integer" &&
                     global->initializer != nullptr,
                     "AST: variable declaration retains name, type and initializer");
        runner.check(prototype && prototype->body == nullptr &&
                     prototype->returnType == "void" && prototype->parameters.size() == 1,
                     "AST: function prototype and parameter metadata are built");
        runner.check(factorial && factorial->body && factorial->body->items.size() >= 4,
                     "AST: function block contains declarations and statements");
    } else {
        runner.check(false, "AST: variable declaration retains name, type and initializer");
        runner.check(false, "AST: function prototype and parameter metadata are built");
        runner.check(false, "AST: function block contains declarations and statements");
    }

    {
        const std::string expressions =
            "expressions: function integer(a: integer, xs: array[]integer) = {\n"
            "  x: integer = -a + 3 * 2 ^ 2;\n"
            "  y: integer = xs[0];\n"
            "  if (!ready && a != 0 || false) print callee(a), \"text\", 'c';\n"
            "  x++; x--;\n"
            "  return x;\n"
            "}\n";
        lexer expressionScan(expressions, "expressions.bminor");
        const std::vector<Token> expressionTokens = expressionScan.tokenize();
        ErrorReporter expressionErrors;
        parser expressionParser(expressionTokens, &expressionErrors);
        std::unique_ptr<Program> expressionProgram = expressionParser.parserProgram();
        const FuncDecl* function = expressionProgram && !expressionProgram->declarations.empty()
            ? dynamic_cast<const FuncDecl*>(expressionProgram->declarations[0].get()) : nullptr;
        runner.check(function && function->parameters.size() == 2 &&
                     function->parameters[1].declaredType == "array[]integer" &&
                     !expressionParser.hasErrors(),
                     "Parser: array parameters, unary/binary precedence, calls, indexing and postfix expressions");
    }

    {
        lexer badScan("broken integer = ;\ngood: integer = 9;", "recovery-top.bminor");
        const std::vector<Token> badTokens = badScan.tokenize();
        ErrorReporter parseErrors;
        parser recovering(badTokens, &parseErrors);
        std::unique_ptr<Program> recovered = recovering.parserProgram();
        runner.check(recovering.hasErrors() && parseErrors.hasErrors(),
                     "Parser: malformed declaration is diagnosed");
        runner.check(recovered && recovered->declarations.size() == 1 &&
                     dynamic_cast<VarDecl*>(recovered->declarations[0].get()) != nullptr,
                     "Parser: panic-mode recovery continues at next declaration");
    }

    {
        lexer badScan("f: function integer() = { x: integer = ; return 1; }", "recovery-block.bminor");
        const std::vector<Token> badTokens = badScan.tokenize();
        ErrorReporter parseErrors;
        parser recovering(badTokens, &parseErrors);
        std::unique_ptr<Program> recovered = recovering.parserProgram();
        const FuncDecl* function = recovered && !recovered->declarations.empty()
            ? dynamic_cast<const FuncDecl*>(recovered->declarations[0].get()) : nullptr;
        bool returnFound = false;
        if (function && function->body) {
            for (const auto& item : function->body->items) {
                if (dynamic_cast<ReturnStmt*>(item.get()) != nullptr) {
                    returnFound = true;
                }
            }
        }
        runner.check(recovering.hasErrors() && returnFound,
                     "Parser: block recovery preserves later valid statements");
    }

    {
        lexer scanWithInvalid("@ good: integer = 1;", "lexical-recovery.bminor");
        const std::vector<Token> tokensWithInvalid = scanWithInvalid.tokenize();
        ErrorReporter parseErrors;
        parser parserAfterLexicalError(tokensWithInvalid, &parseErrors);
        std::unique_ptr<Program> parsed = parserAfterLexicalError.parserProgram();
        runner.check(parsed && parsed->declarations.size() == 1 &&
                     !parserAfterLexicalError.hasErrors() && !parseErrors.hasErrors(),
                     "Parser: lexical INVALID tokens trigger recovery without duplicate syntax errors");
    }

    {
        lexer badInitializer("broken: integer = @;\nafter: integer = 4;", "bad-initializer.bminor");
        const std::vector<Token> badInitializerTokens = badInitializer.tokenize();
        ErrorReporter parseErrors;
        parser recovering(badInitializerTokens, &parseErrors);
        std::unique_ptr<Program> recovered = recovering.parserProgram();
        runner.check(recovered && recovered->declarations.size() == 1 &&
                     !recovering.hasErrors() && !parseErrors.hasErrors() &&
                     dynamic_cast<VarDecl*>(recovered->declarations[0].get())->name == "after",
                     "Parser: lexical error inside initializer recovers at semicolon");
    }

    {
        lexer scanEmpty("", "empty.bminor");
        const std::vector<Token> emptyTokens = scanEmpty.tokenize();
        ErrorReporter emptyErrors;
        parser emptyParser(emptyTokens, &emptyErrors);
        std::unique_ptr<Program> emptyProgram = emptyParser.parserProgram();
        runner.check(emptyProgram && emptyProgram->declarations.empty() &&
                     !emptyParser.hasErrors(),
                     "Parser: empty source is a valid empty program");
    }
}

std::string removeAnsiSequences(const std::string& text) {
    std::string result;
    for (std::size_t i = 0; i < text.size();) {
        if (text[i] == '\033' && i + 1 < text.size() && text[i + 1] == '[') {
            i += 2;
            while (i < text.size() &&
                   !(text[i] >= '@' && text[i] <= '~')) {
                ++i;
            }
            if (i < text.size()) {
                ++i;
            }
        } else {
            result += text[i++];
        }
    }
    return result;
}

void testHighlighterAndErrors(TestRunner& runner) {
    const std::string source =
        "sum: function integer(a: integer) = { return a + 1; }\n"
        "// html <tag> & marker\n";
    lexer scan(source, "highlight.bminor");
    const std::vector<Token> tokens = scan.tokenize();
    parser syntax(tokens);
    std::unique_ptr<Program> program = syntax.parserProgram();

    highlighter painter(source, tokens, *program);
    const std::string html = painter.toHTML();
    const std::string ansi = painter.toANSI();
    runner.check(html.find("<span class=\"function-name\">sum</span>") != std::string::npos,
                 "Highlighter: AST identifies function names in HTML");
    runner.check(html.find("<span class=\"comment\">// html &lt;tag&gt; &amp; marker</span>") != std::string::npos,
                 "Highlighter: comments are styled and HTML-special chars are escaped");
    runner.check(html.find("<pre><code>") != std::string::npos &&
                 html.find(".keyword{") != std::string::npos,
                 "Highlighter: standalone HTML contains pre block and embedded CSS");
    runner.check(ansi.find("\033[") != std::string::npos &&
                 removeAnsiSequences(ansi) == source,
                 "Highlighter: ANSI output contains colors and preserves source exactly");

    {
        const std::string invalidSource = "bad: integer = @;";
        lexer invalidScan(invalidSource, "highlight-invalid.bminor");
        const std::vector<Token> invalidTokens = invalidScan.tokenize();
        parser invalidParser(invalidTokens);
        std::unique_ptr<Program> invalidProgram = invalidParser.parserProgram();
        highlighter invalidPainter(invalidSource, invalidTokens, *invalidProgram);
        runner.check(invalidPainter.toHTML().find("<span class=\"invalid\">@</span>") != std::string::npos,
                     "Highlighter: invalid tokens are visibly highlighted as errors");
    }

    const std::string outputPath = "bminor_test_output.html";
    std::string writeError;
    const bool writeOK = painter.writeHTML(outputPath, &writeError);
    std::ifstream saved(outputPath.c_str(), std::ios::binary);
    std::ostringstream savedContent;
    savedContent << saved.rdbuf();
    saved.close();
    std::remove(outputPath.c_str());
    runner.check(writeOK && savedContent.str() == html,
                 "Highlighter: HTML output is written to disk correctly");

    ErrorReporter reporter;
    reporter.reportLexicalError("sample.bminor", 2, 4, "bad token");
    reporter.reportSyntaxError("sample.bminor", 3, 5, "missing semicolon");
    std::ostringstream diagnostics;
    reporter.print(diagnostics);
    runner.check(reporter.hasErrors() && reporter.count() == 2 &&
                 reporter.hasErrorAt(ErrorKind::Lexical, "sample.bminor", 2, 4),
                 "ErrorReporter: stores and queries diagnostics");
    runner.check(diagnostics.str().find("Lexical error") != std::string::npos &&
                 diagnostics.str().find("Syntax error") != std::string::npos,
                 "ErrorReporter: prints categorized diagnostics");
    reporter.reportInputOutputError("read-only/output.html", "cannot write output");
    runner.check(reporter.hasErrorAt(ErrorKind::InputOutput,
                                     "read-only/output.html", 0, 0),
                 "ErrorReporter: input/output diagnostics are stored");
    reporter.clear();
    runner.check(!reporter.hasErrors() && reporter.count() == 0,
                 "ErrorReporter: clear resets diagnostic collection");
}

} // namespace

int main() {
    TestRunner runner;
    testTokenAndLexer(runner);
    testParserAndAst(runner);
    testHighlighterAndErrors(runner);
    return runner.result();
}
