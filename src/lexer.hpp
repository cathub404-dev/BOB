#pragma once

#include <string>
#include <vector>

namespace BOB {

enum class TokenType {
    Keyword,
    Library,
    Function,
    Identifier,
    String,
    Number,
    Operator,
    Punctuation,
    Comment,
    Whitespace,
    Newline,
    Invalid
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
};

class Lexer {
public:
    std::vector<Token> tokenize(const std::string& source);
};

}
