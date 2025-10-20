#include "chat/protocol.h"
#include <sstream>
#include <algorithm>

namespace chat {

static std::string escape(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (char c : in) {
        switch (c) {
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case ';': out += "\\;"; break;
            case '|': out += "\\|"; break;
            case '=': out += "\\="; break;
            case '\\': out += "\\\\"; break;
            default: out += c; break;
        }
    }
    return out;
}

static std::string unescape(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    bool esc = false;
    for (char c : in) {
        if (!esc) {
            if (c == '\\') { esc = true; }
            else { out += c; }
        } else {
            switch (c) {
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case ';': out += ';'; break;
                case '|': out += '|'; break;
                case '=': out += '='; break;
                case '\\': out += '\\'; break;
                default: out += c; break;
            }
            esc = false;
        }
    }
    return out;
}

std::string encode(const Message& message) {
    std::ostringstream oss;
    oss << escape(message.type) << '|';
    bool first = true;
    for (const auto& f : message.fields) {
        if (!first) oss << ';';
        first = false;
        oss << escape(f.key) << '=' << escape(f.value);
    }
    oss << '\n';
    return oss.str();
}

static std::vector<std::string> split_unescaped(const std::string& s, char delim) {
    std::vector<std::string> parts;
    std::string cur;
    bool esc = false;
    for (char c : s) {
        if (!esc) {
            if (c == '\\') { esc = true; }
            else if (c == delim) { parts.push_back(cur); cur.clear(); }
            else { cur += c; }
        } else {
            cur += '\\';
            cur += c; // keep escape for downstream unescape
            esc = false;
        }
    }
    parts.push_back(cur);
    return parts;
}

std::optional<Message> decode(const std::string& line) {
    auto trimmed = line;
    if (!trimmed.empty() && trimmed.back() == '\n') {
        trimmed.pop_back();
    }
    auto pipePos = std::string::npos;
    bool esc = false;
    for (size_t i = 0; i < trimmed.size(); ++i) {
        char c = trimmed[i];
        if (!esc) {
            if (c == '\\') esc = true;
            else if (c == '|') { pipePos = i; break; }
        } else {
            esc = false;
        }
    }
    if (pipePos == std::string::npos) return std::nullopt;

    Message m;
    m.type = unescape(trimmed.substr(0, pipePos));

    auto rest = trimmed.substr(pipePos + 1);
    auto kvs = split_unescaped(rest, ';');
    for (const auto& kv : kvs) {
        if (kv.empty()) continue;
        auto eqPos = std::string::npos;
        esc = false;
        for (size_t i = 0; i < kv.size(); ++i) {
            char c = kv[i];
            if (!esc) {
                if (c == '\\') esc = true;
                else if (c == '=') { eqPos = i; break; }
            } else {
                esc = false;
            }
        }
        if (eqPos == std::string::npos) continue;
        Field f;
        f.key = unescape(kv.substr(0, eqPos));
        f.value = unescape(kv.substr(eqPos + 1));
        m.fields.push_back(std::move(f));
    }
    return m;
}

std::optional<std::string> getField(const Message& m, const std::string& key) {
    for (const auto& f : m.fields) {
        if (f.key == key) return f.value;
    }
    return std::nullopt;
}

void setField(Message& m, const std::string& key, const std::string& value) {
    for (auto& f : m.fields) {
        if (f.key == key) { f.value = value; return; }
    }
    m.fields.push_back(Field{key, value});
}

} // namespace chat
