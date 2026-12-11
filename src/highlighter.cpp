#include "lexer.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <cctype>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

namespace BOB {

const char* RESET  = "\033[0m";
const char* PURPLE = "\033[38;5;183m";
const char* CYAN   = "\033[38;5;81m";
const char* BLUE   = "\033[38;5;75m";
const char* GREEN  = "\033[38;5;114m";
const char* ORANGE = "\033[38;5;209m";
const char* GRAY   = "\033[38;5;245m";
const char* RED    = "\033[38;5;203m";
const char* WHITE  = "\033[38;5;252m";

const char* getColor(TokenType type) {
    switch (type) {
        case TokenType::Keyword: return PURPLE;
        case TokenType::Library: return CYAN;
        case TokenType::Function: return BLUE;
        case TokenType::String: return GREEN;
        case TokenType::Number: return ORANGE;
        case TokenType::Comment: return GRAY;
        case TokenType::Operator: return ORANGE;
        case TokenType::Invalid: return RED;
        default: return WHITE;
    }
}

}

struct Variable {
    std::string type;
    std::string value;
};

static std::string decodeString(const std::string& value) {
    std::string result;

    for (size_t i = 1; i + 1 < value.size(); ++i) {
        if (value[i] == '\\' && i + 1 < value.size() - 1) {
            ++i;

            switch (value[i]) {
                case 'n': result += '\n'; break;
                case 't': result += '\t'; break;
                case '\\': result += '\\'; break;
                case '"': result += '"'; break;
                default:
                    result += '\\';
                    result += value[i];
                    break;
            }
        } else {
            result += value[i];
        }
    }

    return result;
}

static bool isInteger(const std::string& value) {
    if (value.empty()) return false;

    for (char c : value) {
        if (!std::isdigit(static_cast<unsigned char>(c)))
            return false;
    }

    return true;
}

static bool isDecimal(const std::string& value) {
    size_t dot = value.find('.');

    if (dot == std::string::npos ||
        dot == 0 || dot == value.size() - 1 ||
        value.find('.', dot + 1) != std::string::npos)
        return false;

    return isInteger(value.substr(0, dot)) &&
           isInteger(value.substr(dot + 1));
}

static bool executeOutline(const std::string& message) {
    pid_t pid = fork();

    if (pid < 0) {
        std::cerr << "BOB: Cannot start Python runtime\n";
        return false;
    }

    if (pid == 0) {
        execlp("python", "python",
               "runtime/python/outline_bridge.py",
               message.c_str(), static_cast<char*>(nullptr));

        execlp("python3", "python3",
               "runtime/python/outline_bridge.py",
               message.c_str(), static_cast<char*>(nullptr));

        _exit(127);
    }

    int status = 0;

    if (waitpid(pid, &status, 0) < 0)
        return false;

    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}


static bool executeCclt(
    const std::string& operation,
    const std::string& a,
    const std::string& b,
    std::string& result
) {
    int pipes[2];

    if (pipe(pipes) < 0)
        return false;

    pid_t pid = fork();

    if (pid < 0) {
        close(pipes[0]);
        close(pipes[1]);
        return false;
    }

    if (pid == 0) {
        close(pipes[0]);
        dup2(pipes[1], STDOUT_FILENO);
        close(pipes[1]);

        execlp("python", "python",
               "runtime/python/cclt_bridge.py",
               operation.c_str(),
               a.c_str(),
               b.c_str(),
               static_cast<char*>(nullptr));

        _exit(127);
    }

    close(pipes[1]);

    char buffer[256];
    ssize_t count;

    while ((count = read(pipes[0], buffer, sizeof(buffer))) > 0)
        result.append(buffer, static_cast<size_t>(count));

    close(pipes[0]);

    int status = 0;

    if (waitpid(pid, &status, 0) < 0)
        return false;

    while (!result.empty() &&
           (result.back() == '\n' || result.back() == '\r'))
        result.pop_back();

    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static bool runProgram(const std::vector<BOB::Token>& tokens) {
    std::vector<BOB::Token> code;

    for (const auto& token : tokens) {
        if (token.type == BOB::TokenType::Invalid) {
            std::cerr << "\nBOB Error at "
                      << token.line << ":" << token.column
                      << ": invalid token '" << token.value << "'\n";
            return false;
        }

        if (token.type != BOB::TokenType::Whitespace &&
            token.type != BOB::TokenType::Newline &&
            token.type != BOB::TokenType::Comment) {
            code.push_back(token);
        }
    }

    std::unordered_map<std::string, Variable> variables;
    bool outlineImported = false;
    bool ccltImported = false;
    size_t i = 0;

    while (i < code.size()) {
        const auto& token = code[i];

        // Import the Outline library.
        if (token.type == BOB::TokenType::Keyword &&
            token.value == "show") {

            if (i + 1 >= code.size() ||
                code[i + 1].type != BOB::TokenType::Library) {
                std::cerr << "\nBOB Error: expected a library name\n";
                return false;
            }

            if (code[i + 1].value == "*outline*") {
                outlineImported = true;
            } else if (code[i + 1].value == "*cclt*") {
                ccltImported = true;
            } else {
                std::cerr << "\nBOB Error: unknown library "
                          << code[i + 1].value << "\n";
                return false;
            }

            i += 2;
            continue;
        }

        // Variable declarations: box, wave, cake.
        if (token.type == BOB::TokenType::Keyword &&
            (token.value == "box" ||
             token.value == "wave" ||
             token.value == "cake")) {

            if (i + 3 >= code.size() ||
                code[i + 1].type != BOB::TokenType::Identifier ||
                code[i + 2].value != "=") {
                std::cerr << "\nBOB Error at "
                          << token.line << ":" << token.column
                          << ": invalid variable declaration\n";
                return false;
            }

            std::string type = token.value;
            std::string name = code[i + 1].value;
            const auto& valueToken = code[i + 3];

            std::string value;

            if (type == "box" &&
                valueToken.type == BOB::TokenType::String) {
                value = decodeString(valueToken.value);
            } else if (type == "wave" &&
                       valueToken.type == BOB::TokenType::Number &&
                       isDecimal(valueToken.value)) {
                value = valueToken.value;
            } else if (type == "cake" &&
                       valueToken.type == BOB::TokenType::Number &&
                       isInteger(valueToken.value)) {
                value = valueToken.value;
            } else {
                std::cerr << "\nBOB Type Error at "
                          << token.line << ":" << token.column
                          << ": incompatible value for " << type << "\n";
                return false;
            }

            if (variables.count(name)) {
                std::cerr << "\nBOB Error: variable '"
                          << name << "' already declared\n";
                return false;
            }

            variables[name] = {type, value};
            i += 4;
            continue;
        }

        // Outline function calls.
        if (token.type == BOB::TokenType::Identifier &&
            token.value == "outline") {

            if (!outlineImported) {
                std::cerr << "\nBOB Error: outline library not imported\n";
                return false;
            }

            // Handle expressions such as outline(cclt.add(a, b)).
            if (i + 2 < code.size() &&
                code[i + 2].value == "cclt") {

                if (!ccltImported) {
                    std::cerr << "\nBOB Error: cclt library not imported\n";
                    return false;
                }

                if (i + 10 >= code.size() ||
                    code[i + 3].value != "." ||
                    code[i + 5].value != "(" ||
                    code[i + 7].value != "," ||
                    code[i + 9].value != ")" ||
                    code[i + 10].value != ")") {
                    std::cerr << "\nBOB Error: invalid CCLT expression\n";
                    return false;
                }

                std::string operation = code[i + 4].value;

                if (operation != "add" && operation != "sub" &&
                    operation != "mul" && operation != "div") {
                    std::cerr << "\nBOB Error: unknown CCLT operation '"
                              << operation << "'\n";
                    return false;
                }

                auto getNumber = [&](const BOB::Token& argument,
                                     std::string& value) -> bool {
                    if (argument.type == BOB::TokenType::Number) {
                        value = argument.value;
                        return true;
                    }

                    if (argument.type == BOB::TokenType::Identifier) {
                        auto found = variables.find(argument.value);

                        if (found == variables.end())
                            return false;

                        if (found->second.type == "box")
                            return false;

                        value = found->second.value;
                        return true;
                    }

                    return false;
                };

                std::string a;
                std::string b;
                std::string result;

                if (!getNumber(code[i + 6], a) ||
                    !getNumber(code[i + 8], b)) {
                    std::cerr << "\nBOB Error: CCLT requires numeric arguments\n";
                    return false;
                }

                if (!executeCclt(operation, a, b, result)) {
                    std::cerr << "\nBOB Error: CCLT runtime failed\n";
                    return false;
                }

                if (!executeOutline(result)) {
                    std::cerr << "\nBOB Error: Outline runtime failed\n";
                    return false;
                }

                i += 11;
                continue;
            }

            if (i + 3 >= code.size() ||
                code[i + 1].value != "(" ||
                code[i + 3].value != ")") {
                std::cerr << "\nBOB Error at "
                          << token.line << ":" << token.column
                          << ": expected outline(argument)\n";
                return false;
            }

            const auto& argument = code[i + 2];
            std::string message;

            if (argument.type == BOB::TokenType::String) {
                message = decodeString(argument.value);
            } else if (argument.type == BOB::TokenType::Number) {
                message = argument.value;
            } else if (argument.type == BOB::TokenType::Identifier) {
                auto found = variables.find(argument.value);

                if (found == variables.end()) {
                    std::cerr << "\nBOB Error: unknown variable '"
                              << argument.value << "'\n";
                    return false;
                }

                message = found->second.value;
            } else {
                std::cerr << "\nBOB Error: invalid Outline argument\n";
                return false;
            }

            if (!executeOutline(message)) {
                std::cerr << "\nBOB Error: Outline runtime failed\n";
                return false;
            }

            i += 4;
            continue;
        }

        std::cerr << "\nBOB Error at "
                  << token.line << ":" << token.column
                  << ": unexpected token '" << token.value << "'\n";
        return false;
    }

    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: bob <file.bob>\n";
        return 1;
    }

    std::ifstream file(argv[1]);

    if (!file) {
        std::cerr << "BOB: Cannot open file\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    BOB::Lexer lexer;
    auto tokens = lexer.tokenize(buffer.str());

    for (const auto& token : tokens) {
        std::cout << BOB::getColor(token.type)
                  << token.value << BOB::RESET;
    }

    std::cout << "\n";

    return runProgram(tokens) ? 0 : 1;
}
