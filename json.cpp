#include "json.h"

#include <cctype>

namespace catalogue {
namespace json {

constexpr int PRINT_INDENT_STEP = 2;

struct NodePrint {
    const bool in_dict;
    const int indent;
    std::ostream &output;

    void PrintIndent() const {
        for (int i = 0; i < indent; ++i) {
            output.put(' ');
        }
    }

    void operator()(std::nullptr_t) {
        if (!in_dict) {
            PrintIndent();
        }
        output << "null";
    }

    void operator()(const bool value) {
        if (!in_dict) {
            PrintIndent();
        }
        output << (value ? "true" : "false");
    }

    void operator()(const int value) {
        if (!in_dict) {
            PrintIndent();
        }
        output << value;
    }

    void operator()(const double value) {
        if (!in_dict) {
            PrintIndent();
        }
        output << value;
    }
    
    void operator()(const std::string &value) {
        if (!in_dict) {
            PrintIndent();
        }
        output << '"';
        for (char c : value) {
            switch (c) {
                case '\r':
                    output << "\\r";
                    break;
                case '\n':
                    output << "\\n";
                    break;
                case '\t':
                    output << "\\t";
                    break;
                case '"':
                    output << "\\\"";
                    break;
                case '\\':
                    output << "\\\\";
                    break;
                default:
                    output << c;
            }
        }
        output << '"';
    }

    void operator()(const Array &value) {
        if (!in_dict) {
            PrintIndent();
        }
        output << '[';

        if (value.empty() == false) {
            output << '\n';
            for (size_t i = 0; i < value.size() - 1; ++i) {
                value.at(i).Print(output, indent + PRINT_INDENT_STEP, false);
                output << ",\n";
            }

            value.back().Print(output, indent + PRINT_INDENT_STEP, false);
            output << '\n';
            PrintIndent();
        }
        
        output << ']';
    }

    void operator()(const Dict &value) {
        if (!in_dict) {
            PrintIndent();
        }
        output << '{';
        
        if (value.empty() == false) {
            output << '\n';
            size_t dict_size = value.size();
            for (const std::pair<const std::string, Node> &entry : value) {
                Node(entry.first).Print(output, indent + PRINT_INDENT_STEP, false);
                output << ": ";
                entry.second.Print(output, indent + PRINT_INDENT_STEP, true);

                if (--dict_size) {
                    output << ',';
                }

                output << '\n';
            }

            PrintIndent();
        }

        output << '}';
    }
};

std::ostream & Node::Print(std::ostream &output, const int print_indent, const bool in_dict) const {
    std::visit(NodePrint{in_dict, print_indent, output}, GetValue());
    return output;
}

void ReadChar(std::istream &input, std::string &parsed_num) {
    parsed_num.push_back(static_cast<char>(input.get()));

    if (!input) {
        throw ParsingError("Failed to read number from stream");
    }
}

void ReadDigits(std::istream &input, std::string &parsed_num) {
    if (std::isdigit(input.peek()) == 0) {
        throw ParsingError("A digit is expected");
    }

    while (std::isdigit(input.peek())) {
        ReadChar(input, parsed_num);
    }
}

bool LoadNumber(std::istream &input, int &int_num, double &double_num) {
    std::string parsed_num;

    if (input.peek() == '-') {
        ReadChar(input, parsed_num);
    }

    if (input.peek() == '0') {
        ReadChar(input, parsed_num);
    } else {
        ReadDigits(input, parsed_num);
    }

    bool is_int = true;
    if (input.peek() == '.') {
        ReadChar(input, parsed_num);
        ReadDigits(input, parsed_num);
        is_int = false;
    }

    if (int ch = input.peek(); ch == 'e' || ch == 'E') {
        ReadChar(input, parsed_num);

        if (ch = input.peek(); ch == '+' || ch == '-') {
            ReadChar(input, parsed_num);
        }

        ReadDigits(input, parsed_num);
        is_int = false;
    }

    try {
        if (is_int) {
            try {
                int_num = std::stoi(parsed_num);
                return true;
            } catch (...) {
            }
        }

        double_num = std::stod(parsed_num);
        return false;
    } catch (...) {
        throw ParsingError("Failed to convert " + parsed_num + " to number");
    }
}

std::string LoadString(std::istream &input) {
    auto it = std::istreambuf_iterator<char>(input);
    auto end = std::istreambuf_iterator<char>();
    std::string s;

    for (;;) {
        if (it == end) {
            throw ParsingError("String parsing error");
        }

        const char ch = *it;
        if (ch == '"') {
            ++it;
            break;
        } else if (ch == '\\') {
            ++it;
            if (it == end) {
                throw ParsingError("String parsing error");
            }

            const char escaped_char = *(it);
            switch (escaped_char) {
                case 'n':
                    s.push_back('\n');
                    break;
                case 't':
                    s.push_back('\t');
                    break;
                case 'r':
                    s.push_back('\r');
                    break;
                case '"':
                    s.push_back('"');
                    break;
                case '\\':
                    s.push_back('\\');
                    break;
                default:
                    throw ParsingError("Unrecognized escape sequence \\" + escaped_char);
            }
        } else if (ch == '\n' || ch == '\r') {
            throw ParsingError("Unexpected end of line");
        } else {
            s.push_back(ch);
        }
        ++it;
    }

    return s;
}

Array LoadArray(std::istream &input) {
    Array arr;

    for (char c; input >> c;) {
        switch (c) {
            case ' ':
            case '\t':
            case '\r':
            case '\n':
            case ',':
                continue;
            case ']':
                return arr;
            default:
                input.putback(c);
                arr.push_back(LoadNode(input));
        }
    }

    throw ParsingError("");
}

Dict LoadDict(std::istream &input) {
    Dict dict;

    for (char c; input >> c;) {
        switch (c) {
            case ' ':
            case '\t':
            case '\r':
            case '\n':
            case ',':
                continue;
            case '}':
                return dict;
            default:
            {
                std::string key = LoadString(input);
                input >> c;
                dict[std::move(key)] = LoadNode(input);
            }
        }
    }

    throw ParsingError("");
}

Node LoadNode(std::istream &input) {
    for (char c; input >> c;) {
        switch (c) {
            case ' ':
            case '\t':
            case '\r':
            case '\n':
                continue;
            case '[':
                return Node(LoadArray(input));
            case '{':
                return Node(LoadDict(input));
            case 'n':
                if (!(input >> c) || (c != 'u')) {
                    throw ParsingError("");
                }

                if (!(input >> c) || (c != 'l')) {
                    throw ParsingError("");
                }

                if (!(input >> c) || (c != 'l')) {
                    throw ParsingError("");
                }

                if (input >> c) {
                    switch (c) {
                        case ' ':
                        case '\t':
                        case '\r':
                        case '\n':
                        case ',':
                            break;
                        case ']':
                        case '}':
                            input.putback(c);
                            break;
                        default:
                            throw ParsingError("");
                    }
                }

                return Node();
            case 't':
                if (!(input >> c) || (c != 'r')) {
                    throw ParsingError("");
                }

                if (!(input >> c) || (c != 'u')) {
                    throw ParsingError("");
                }

                if (!(input >> c) || (c != 'e')) {
                    throw ParsingError("");
                }

                if (input >> c) {
                    switch (c) {
                        case ' ':
                        case '\t':
                        case '\r':
                        case '\n':
                        case ',':
                            break;
                        case ']':
                        case '}':
                            input.putback(c);
                            break;
                        default:
                            throw ParsingError("");
                    }
                }

                return Node(true);
            case 'f':
                if (!(input >> c) || (c != 'a')) {
                    throw ParsingError("");
                }

                if (!(input >> c) || (c != 'l')) {
                    throw ParsingError("");
                }

                if (!(input >> c) || (c != 's')) {
                    throw ParsingError("");
                }

                if (!(input >> c) || (c != 'e')) {
                    throw ParsingError("");
                }

                if (input >> c) {
                    switch (c) {
                        case ' ':
                        case '\t':
                        case '\r':
                        case '\n':
                        case ',':
                            break;
                        case ']':
                        case '}':
                            input.putback(c);
                            break;
                        default:
                            throw ParsingError("");
                    }
                }

                return Node(false);
            case '"':
                return Node(LoadString(input));
            default:
                if (std::isdigit(c) || (c == '-')) {
                    int int_num = 0;
                    double double_num = 0;

                    input.putback(c);

                    if (LoadNumber(input, int_num, double_num)) {
                        return Node(int_num);
                    } else {
                        return Node(double_num);
                    }
                }

                throw ParsingError("");
        }
    }

    throw ParsingError("");
}

}
}