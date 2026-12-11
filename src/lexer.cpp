#include "lexer.hpp"

#include <cctype>

namespace BOB {

std::vector<Token> Lexer::tokenize(const std::string& source) {
    std::vector<Token> tokens;

    size_t i = 0;
    int line = 1;
    int column = 1;

    auto add = [&](TokenType type, size_t start,
                   size_t end, int tokenLine, int tokenColumn) {
        tokens.push_back({
            type,
            source.substr(start, end - start),
            tokenLine,
            tokenColumn
        });
    };

    while (i < source.size()) {
        size_t start = i;
        int startLine = line;
        int startColumn = column;

        char c = source[i];

        // Newlines
        if (c == '\n') {
            add(TokenType::Newline, i, i + 1, line, column);
            ++i;
            ++line;
            column = 1;
            continue;
        }

        // Whitespace
        if (c == ' ' || c == '\t' || c == '\r') {
            while (i < source.size() &&
                   (source[i] == ' ' ||
                    source[i] == '\t' ||
                    source[i] == '\r')) {
                ++i;
                ++column;
            }

            add(TokenType::Whitespace, start, i,
                startLine, startColumn);
            continue;
        }

        // Comments
        if (c == '/' && i + 1 < source.size()
            && source[i + 1] == '/') {
            while (i < source.size() && source[i] != '\n') {
                ++i;
                ++column;
            }

            add(TokenType::Comment, start, i,
                startLine, startColumn);
            continue;
        }

        // Strings
        if (c == '"') {
            ++i;
            ++column;
            bool closed = false;

            while (i < source.size()) {
                char ch = source[i];

                if (ch == '\n')
                    break;

                ++i;
                ++column;

                if (ch == '\\' && i < source.size()) {
                    ++i;
                    ++column;
                    continue;
                }

                if (ch == '"') {
                    closed = true;
                    break;
                }
            }

            add(closed ? TokenType::String : TokenType::Invalid,
                start, i, startLine, startColumn);
            continue;
        }

        // Library names: *outline*
        if (c == '*') {
            ++i;
            ++column;

            while (i < source.size() &&
                   source[i] != '*' &&
                   source[i] != '\n') {
                ++i;
                ++column;
            }

            if (i < source.size() && source[i] == '*') {
                ++i;
                ++column;
                add(TokenType::Library, start, i,
                    startLine, startColumn);
            } else {
                add(TokenType::Invalid, start, i,
                    startLine, startColumn);
            }

            continue;
        }

        // Identifiers and keywords
        if (std::isalpha(static_cast<unsigned char>(c))
            || c == '_') {
            ++i;
            ++column;

            while (i < source.size()) {
                char ch = source[i];

                if (!std::isalnum(static_cast<unsigned char>(ch))
                    && ch != '_')
                    break;

                ++i;
                ++column;
            }

            std::string word = source.substr(start, i - start);

            if (word == "show" || word == "box" ||
                word == "wave" || word == "cake" || word == "fn" ||
                word == "let" || word == "const" ||
                word == "if" || word == "else" ||
                word == "while" || word == "for" ||
                word == "return" || word == "true" ||
                word == "false") {
                add(TokenType::Keyword, start, i,
                    startLine, startColumn);
            } else if (word == "print") {
                add(TokenType::Function, start, i,
                    startLine, startColumn);
            } else {
                add(TokenType::Identifier, start, i,
                    startLine, startColumn);
            }

            continue;
        }

        // Integer and decimal numbers
        if (std::isdigit(static_cast<unsigned char>(c))) {
            while (i < source.size() &&
                   std::isdigit(static_cast<unsigned char>(source[i]))) {
                ++i;
                ++column;
            }

            if (i + 1 < source.size() &&
                source[i] == '.' &&
                std::isdigit(static_cast<unsigned char>(source[i + 1]))) {
                ++i;
                ++column;

                while (i < source.size() &&
                       std::isdigit(static_cast<unsigned char>(source[i]))) {
                    ++i;
                    ++column;
                }
            }

            add(TokenType::Number, start, i,
                startLine, startColumn);
            continue;
        }

        // Semicolons are forbidden in BOB
        if (c == ';') {
            ++i;
            ++column;

            add(TokenType::Invalid, start, i,
                startLine, startColumn);
            continue;
        }

        // Operators
            if (c == '+' || c == '-' || c == '*' ||
                c == '=' || c == '/' || c == '<' || c == '>') {
            ++i;
            ++column;

            if (i < source.size() && source[i] == '=') {
                ++i;
                ++column;
            }

            add(TokenType::Operator, start, i,
                startLine, startColumn);
            continue;
        }

        // Punctuation and block delimiters
        if (c == '(' || c == ')' ||
            c == '{' || c == '}' ||
            c == ',' || c == '.') {
            ++i;
            ++column;

            add(TokenType::Punctuation, start, i,
                startLine, startColumn);
            continue;
        }

        // Unknown characters
        ++i;
        ++column;

        add(TokenType::Invalid, start, i,
            startLine, startColumn);
    }

    return tokens;
}

}
