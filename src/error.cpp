#include "error.hpp"

#include <iostream>

void ErrorReporter::report(ErrorKind kind,
                           const std::string& filename,
                           int line,
                           int column,
                           const std::string& message) {
    CompilerError error;
    error.kind = kind;
    error.filename = filename;
    error.line = line;
    error.column = column;
    error.message = message;
    errors.push_back(error);
}

void ErrorReporter::reportLexicalError(const std::string& filename,
                                       int line,
                                       int column,
                                       const std::string& message) {
    report(ErrorKind::Lexical, filename, line, column, message);
}

void ErrorReporter::reportLexicalError(const Token& token,
                                       const std::string& message) {
    reportLexicalError(token.filename, token.line, token.column, message);
}

void ErrorReporter::reportSyntaxError(const std::string& filename,
                                      int line,
                                      int column,
                                      const std::string& message) {
    report(ErrorKind::Syntax, filename, line, column, message);
}

void ErrorReporter::reportSyntaxError(const Token& token,
                                      const std::string& message) {
    reportSyntaxError(token.filename, token.line, token.column, message);
}

void ErrorReporter::reportInputOutputError(const std::string& filename,
                                           const std::string& message) {
    report(ErrorKind::InputOutput, filename, 0, 0, message);
}

bool ErrorReporter::hasErrors() const {
    return !errors.empty();
}

std::size_t ErrorReporter::count() const {
    return errors.size();
}

bool ErrorReporter::hasErrorAt(ErrorKind kind,
                               const std::string& filename,
                               int line,
                               int column) const {
    for (std::size_t i = 0; i < errors.size(); ++i) {
        const CompilerError& error = errors[i];
        if (error.kind == kind && error.filename == filename &&
            error.line == line && error.column == column) {
            return true;
        }
    }
    return false;
}

const std::vector<CompilerError>& ErrorReporter::getErrors() const {
    return errors;
}

const char* ErrorReporter::kindName(ErrorKind kind) {
    switch (kind) {
        case ErrorKind::Lexical:
            return "Lexical error";
        case ErrorKind::Syntax:
            return "Syntax error";
        case ErrorKind::InputOutput:
            return "Input/output error";
    }
    return "Error";
}

void ErrorReporter::print(std::ostream& output) const {
    for (std::size_t i = 0; i < errors.size(); ++i) {
        const CompilerError& error = errors[i];

        if (!error.filename.empty()) {
            output << error.filename;
        }
        else {
            output << "<input>";
        }

        if (error.line > 0 && error.column > 0) {
            output << ':' << error.line << ':' << error.column;
        }

        output << ": " << kindName(error.kind) << ": "
               << error.message << '\n';
    }
}

void ErrorReporter::clear() {
    errors.clear();
}
