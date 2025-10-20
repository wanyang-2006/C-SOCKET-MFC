#pragma once
#include <string>
#include <vector>
#include <optional>

namespace chat {

// Simple line-oriented JSON-ish protocol (without external deps) using key=value; pairs.
// Message format: TYPE|key=value;key2=value2\n
struct Field {
    std::string key;
    std::string value;
};

struct Message {
    std::string type; // e.g., REGISTER, LOGIN, ADD_FRIEND, CREATE_GROUP, JOIN_GROUP, SEND_MSG
    std::vector<Field> fields;
};

std::string encode(const Message& message);
std::optional<Message> decode(const std::string& line);

// Helpers
std::optional<std::string> getField(const Message& m, const std::string& key);
void setField(Message& m, const std::string& key, const std::string& value);

} // namespace chat
