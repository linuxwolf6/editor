#pragma once

#include <cstddef>
#include <cctype>
#include <istream>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace nlohmann
{
class ordered_json
{
public:
    enum class kind
    {
        null,
        boolean,
        string,
        object,
        array,
    };

    using object_t = std::vector<std::pair<std::string, ordered_json>>;
    using array_t = std::vector<ordered_json>;

    ordered_json() = default;
    ordered_json(std::nullptr_t) {}
    ordered_json(bool value) : m_kind(kind::boolean), m_bool(value) {}
    ordered_json(const char *value) : m_kind(kind::string), m_string(value ? value : "") {}
    ordered_json(const std::string &value) : m_kind(kind::string), m_string(value) {}

    static ordered_json object()
    {
        ordered_json value;
        value.m_kind = kind::object;
        return value;
    }

    static ordered_json array()
    {
        ordered_json value;
        value.m_kind = kind::array;
        return value;
    }

    void push_back(const ordered_json &element)
    {
        ensureArray();
        m_array.push_back(element);
    }

    ordered_json &operator=(bool value)
    {
        m_kind = kind::boolean;
        m_bool = value;
        return *this;
    }

    ordered_json &operator=(const char *value)
    {
        m_kind = kind::string;
        m_string = value ? value : "";
        return *this;
    }

    ordered_json &operator=(const std::string &value)
    {
        m_kind = kind::string;
        m_string = value;
        return *this;
    }

    ordered_json &operator[](size_t index)
    {
        ensureArray();
        if (index >= m_array.size())
        {
            m_array.resize(index + 1);
        }
        return m_array[index];
    }

    const ordered_json &operator[](size_t index) const
    {
        static ordered_json nullValue;
        if (m_kind != kind::array || index >= m_array.size())
        {
            return nullValue;
        }
        return m_array[index];
    }

    size_t size() const
    {
        if (m_kind == kind::array)
        {
            return m_array.size();
        }
        if (m_kind == kind::object)
        {
            return m_object.size();
        }
        return 0;
    }

    ordered_json &operator[](const std::string &key)
    {
        ensureObject();
        for (auto &entry : m_object)
        {
            if (entry.first == key)
            {
                return entry.second;
            }
        }
        m_object.emplace_back(key, ordered_json{});
        return m_object.back().second;
    }

    const ordered_json &operator[](const std::string &key) const
    {
        static ordered_json nullValue;
        if (m_kind != kind::object)
        {
            return nullValue;
        }
        for (const auto &entry : m_object)
        {
            if (entry.first == key)
            {
                return entry.second;
            }
        }
        return nullValue;
    }

    template <typename T>
    T get() const;

    std::string dump(int indent = -1) const
    {
        std::ostringstream out;
        dumpImpl(out, indent, 0);
        return out.str();
    }

    friend bool operator==(const ordered_json &lhs, const char *rhs)
    {
        return lhs.m_kind == kind::string && lhs.m_string == (rhs ? rhs : "");
    }

    friend bool operator==(const char *lhs, const ordered_json &rhs)
    {
        return rhs == lhs;
    }

    friend bool operator==(const ordered_json &lhs, const std::string &rhs)
    {
        return lhs.m_kind == kind::string && lhs.m_string == rhs;
    }

    friend bool operator==(const std::string &lhs, const ordered_json &rhs)
    {
        return rhs == lhs;
    }

private:
    kind m_kind = kind::null;
    bool m_bool = false;
    std::string m_string;
    object_t m_object;
    array_t m_array;

    void ensureObject()
    {
        if (m_kind != kind::object)
        {
            m_kind = kind::object;
            m_object.clear();
            m_array.clear();
            m_string.clear();
            m_bool = false;
        }
    }

    void ensureArray()
    {
        if (m_kind != kind::array)
        {
            m_kind = kind::array;
            m_array.clear();
            m_object.clear();
            m_string.clear();
            m_bool = false;
        }
    }

    static std::string escape(const std::string &input)
    {
        std::string output;
        output.reserve(input.size());
        for (char ch : input)
        {
            switch (ch)
            {
            case '\\': output += "\\\\"; break;
            case '"': output += "\\\""; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default: output += ch; break;
            }
        }
        return output;
    }

    void dumpImpl(std::ostringstream &out, int indent, int depth) const
    {
        switch (m_kind)
        {
        case kind::null:
            out << "null";
            break;
        case kind::boolean:
            out << (m_bool ? "true" : "false");
            break;
        case kind::string:
            out << '"' << escape(m_string) << '"';
            break;
        case kind::object:
            dumpObject(out, indent, depth);
            break;
        case kind::array:
            dumpArray(out, indent, depth);
            break;
        }
    }

    void dumpObject(std::ostringstream &out, int indent, int depth) const
    {
        out << "{";
        if (!m_object.empty())
        {
            const bool pretty = (indent >= 0);
            if (pretty)
            {
                out << "\n";
            }
            for (size_t i = 0; i < m_object.size(); ++i)
            {
                const auto &entry = m_object[i];
                if (pretty)
                {
                    out << std::string((depth + 1) * indent, ' ');
                }
                out << '"' << escape(entry.first) << '"' << ":";
                if (pretty)
                {
                    out << ' ';
                }
                entry.second.dumpImpl(out, indent, depth + 1);
                if (i + 1 < m_object.size())
                {
                    out << ",";
                }
                if (pretty)
                {
                    out << "\n";
                }
            }
            if (pretty)
            {
                out << std::string(depth * indent, ' ');
            }
        }
        out << "}";
    }

    void dumpArray(std::ostringstream &out, int indent, int depth) const
    {
        out << "[";
        if (!m_array.empty())
        {
            const bool pretty = (indent >= 0);
            if (pretty)
            {
                out << "\n";
            }
            for (size_t i = 0; i < m_array.size(); ++i)
            {
                if (pretty)
                {
                    out << std::string((depth + 1) * indent, ' ');
                }
                m_array[i].dumpImpl(out, indent, depth + 1);
                if (i + 1 < m_array.size())
                {
                    out << ",";
                }
                if (pretty)
                {
                    out << "\n";
                }
            }
            if (pretty)
            {
                out << std::string(depth * indent, ' ');
            }
        }
        out << "]";
    }

    class parser
    {
    public:
        explicit parser(const std::string &input) : m_input(input) {}

        ordered_json parse()
        {
            skipWhitespace();
            auto value = parseValue();
            skipWhitespace();
            return value;
        }

    private:
        const std::string &m_input;
        size_t m_pos = 0;

        void skipWhitespace()
        {
            while (m_pos < m_input.size() && std::isspace(static_cast<unsigned char>(m_input[m_pos])))
            {
                ++m_pos;
            }
        }

        bool consume(char ch)
        {
            skipWhitespace();
            if (m_pos < m_input.size() && m_input[m_pos] == ch)
            {
                ++m_pos;
                return true;
            }
            return false;
        }

        ordered_json parseValue()
        {
            skipWhitespace();
            if (m_pos >= m_input.size())
            {
                return ordered_json{};
            }

            const char ch = m_input[m_pos];
            if (ch == '{')
            {
                return parseObject();
            }
            if (ch == '[')
            {
                return parseArray();
            }
            if (ch == '"')
            {
                return ordered_json{parseString()};
            }
            if (m_input.compare(m_pos, 4, "true") == 0)
            {
                m_pos += 4;
                return ordered_json{true};
            }
            if (m_input.compare(m_pos, 5, "false") == 0)
            {
                m_pos += 5;
                return ordered_json{false};
            }
            if (m_input.compare(m_pos, 4, "null") == 0)
            {
                m_pos += 4;
                return ordered_json{};
            }
            return ordered_json{};
        }

        ordered_json parseArray()
        {
            ordered_json value = ordered_json::array();
            consume('[');
            skipWhitespace();
            if (consume(']'))
            {
                return value;
            }

            while (m_pos < m_input.size())
            {
                ordered_json element = parseValue();
                value.m_array.push_back(element);
                skipWhitespace();
                if (consume(']'))
                {
                    break;
                }
                consume(',');
            }
            return value;
        }

        ordered_json parseObject()
        {
            ordered_json value = ordered_json::object();
            consume('{');
            skipWhitespace();
            if (consume('}'))
            {
                return value;
            }

            while (m_pos < m_input.size())
            {
                const std::string key = parseString();
                consume(':');
                ordered_json child = parseValue();
                value.m_object.emplace_back(key, child);
                skipWhitespace();
                if (consume('}'))
                {
                    break;
                }
                consume(',');
            }
            return value;
        }

        std::string parseString()
        {
            std::string value;
            if (!consume('"'))
            {
                return value;
            }

            while (m_pos < m_input.size())
            {
                const char ch = m_input[m_pos++];
                if (ch == '"')
                {
                    break;
                }
                if (ch == '\\' && m_pos < m_input.size())
                {
                    const char esc = m_input[m_pos++];
                    switch (esc)
                    {
                    case '"': value += '"'; break;
                    case '\\': value += '\\'; break;
                    case '/': value += '/'; break;
                    case 'b': value += '\b'; break;
                    case 'f': value += '\f'; break;
                    case 'n': value += '\n'; break;
                    case 'r': value += '\r'; break;
                    case 't': value += '\t'; break;
                    default: value += esc; break;
                    }
                }
                else
                {
                    value += ch;
                }
            }

            return value;
        }
    };

    friend std::istream &operator>>(std::istream &is, ordered_json &value)
    {
        std::ostringstream buffer;
        buffer << is.rdbuf();
        value = parser(buffer.str()).parse();
        return is;
    }
};

template <>
inline bool ordered_json::get<bool>() const
{
    return m_kind == kind::boolean ? m_bool : false;
}

template <>
inline std::string ordered_json::get<std::string>() const
{
    return m_kind == kind::string ? m_string : std::string{};
}

using json = ordered_json;
}
