#ifndef ERROR_HPP
#define ERROR_HPP

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

#include "token.hpp"

enum class ErrorKind {
    Lexical,
    Syntax,
    InputOutput
};

struct CompilerError {
    ErrorKind kind;
    std::string filename;
    std::string message;
    int line;
    int column;
};

// Collects compiler diagnostics in one place and prints them consistently.
class ErrorReporter {
public:
    void report(ErrorKind kind,
                const std::string& filename,
                int line,
                int column,
                const std::string& message);

    void reportLexicalError(const std::string& filename,
                            int line,
                            int column,
                            const std::string& message);

    void reportLexicalError(const Token& token,
                            const std::string& message);

    void reportSyntaxError(const std::string& filename,
                           int line,
                           int column,
                           const std::string& message);

    void reportSyntaxError(const Token& token,
                           const std::string& message);

    void reportInputOutputError(const std::string& filename,
                                const std::string& message);

    bool hasErrors() const;
    std::size_t count() const;
    bool hasErrorAt(ErrorKind kind,
                    const std::string& filename,
                    int line,
                    int column) const;

    const std::vector<CompilerError>& getErrors() const;
    void print(std::ostream& output) const;
    void clear();

private:
    std::vector<CompilerError> errors;

    static const char* kindName(ErrorKind kind);
};

#endif // ERROR_HPP
