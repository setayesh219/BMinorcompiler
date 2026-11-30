#ifndef HIGHLIGHTER_HPP
#define HIGHLIGHTER_HPP

#include <string>
#include <vector>

#include "ast.hpp"
#include "token.hpp"

class highlighter {
public:
    highlighter(const std::string& source,
                const std::vector<Token>& tokens,
                const Program& syntaxTree);

    std::string toANSI() const;

    std::string toHTML() const;

    bool writeHTML(const std::string& outputPath,
                   std::string* errorMessage = nullptr) const;

private:
    std::string source;
    std::vector<Token> tokens;
    const Program& syntaxTree;
};

#endif 
