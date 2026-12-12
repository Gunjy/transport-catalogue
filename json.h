#pragma once

#include <iostream>
#include <stdexcept>
#include <map>
#include <string>
#include <vector>
#include <variant>

namespace catalogue {
namespace json {

class Node;

using Dict = std::map<std::string, Node>;
using Array = std::vector<Node>;

class ParsingError : public std::runtime_error {
public:
    using runtime_error::runtime_error;
};

class Node : private std::variant<std::nullptr_t, bool, int, double, std::string, Array, Dict> {
public:
    using Value = std::variant<std::nullptr_t, bool, int, double, std::string, Array, Dict>;
    using variant::variant;

    bool IsNull() const {
        return std::holds_alternative<std::nullptr_t>(*this);
    }

    bool IsBool() const {
        return std::holds_alternative<bool>(*this);
    }

    bool IsInt() const {
        return std::holds_alternative<int>(*this);
    }

    bool IsDouble() const {
        return std::holds_alternative<int>(*this) || std::holds_alternative<double>(*this);
    }

    bool IsPureDouble() const {
        return std::holds_alternative<double>(*this);
    }

    bool IsString() const {
        return std::holds_alternative<std::string>(*this);
    }

    bool IsArray() const {
        return std::holds_alternative<Array>(*this);
    }

    bool IsMap() const {
        return std::holds_alternative<Dict>(*this);
    }

    bool AsBool() const {
        if (IsBool()) {
            return std::get<bool>(*this);
        }

        throw std::logic_error("");
    }

    int AsInt() const {
        if (IsInt()) {
            return std::get<int>(*this);
        }

        throw std::logic_error("");
    }

    double AsDouble() const {
        if (IsInt()) {
            return static_cast<double>(std::get<int>(*this));
        } else if (IsPureDouble()) {
            return std::get<double>(*this);
        }

        throw std::logic_error("");
    }

    const std::string & AsString() const {
        if (IsString()) {
            return std::get<std::string>(*this);
        }

        throw std::logic_error("");
    }

    const Array & AsArray() const {
        if (IsArray()) {
            return std::get<Array>(*this);
        }

        throw std::logic_error("");
    }

    const Dict & AsMap() const {
        if (IsMap()) {
            return std::get<Dict>(*this);
        }

        throw std::logic_error("");
    }

    const Value & GetValue() const {
        return *this;
    }

    std::ostream & Print(std::ostream &output, const int print_indent, const bool in_dict) const;
};

inline bool operator==(const Node &left, const Node &right) {
    return (left.GetValue().index() == right.GetValue().index()) && (left.GetValue() == right.GetValue());
}

inline bool operator!=(const Node &left, const Node &right) {
    return !(left == right);
}

inline std::ostream & operator<<(std::ostream &output, const Node &node) {
    node.Print(output, 0, false);
    return output;
}

Node LoadNode(std::istream &input);

}
}
