#include "utils.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace ansi {
const std::string RESET = "\033[0m";
const std::string RED = "\033[31m";
const std::string GREEN = "\033[32m";
const std::string YELLOW = "\033[33m";
const std::string BLUE = "\033[34m";
const std::string CYAN = "\033[36m";
const std::string MAGENTA = "\033[35m";
const std::string BOLD = "\033[1m";
}

Logger::Logger(const std::string& filename) : file_(filename, std::ios::app) {}

void Logger::log(const std::string& level, const std::string& message) {
    if (!file_.is_open()) {
        return;
    }

    file_ << "[" << currentTimestamp() << "] "
          << "[" << level << "] "
          << message << '\n';
}

std::string trim(const std::string& text) {
    const std::size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }

    const std::size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> parts;
    std::string token;
    bool inQuotes = false;

    for (char character : line) {
        if (character == '"') {
            inQuotes = !inQuotes;
            continue;
        }

        if (std::isspace(static_cast<unsigned char>(character)) && !inQuotes) {
            if (!token.empty()) {
                parts.push_back(token);
                token.clear();
            }
            continue;
        }

        token.push_back(character);
    }

    if (!token.empty()) {
        parts.push_back(token);
    }

    return parts;
}

std::string toUpper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::toupper(ch));
    });

    return text;
}

std::string join(const std::vector<std::string>& items, const std::string& separator) {
    std::ostringstream output;

    for (std::size_t index = 0; index < items.size(); ++index) {
        output << items[index];
        if (index + 1 < items.size()) {
            output << separator;
        }
    }

    return output.str();
}

namespace {

unsigned long long fnv1a64(const std::string& input) {
    const unsigned long long offsetBasis = 1469598103934665603ULL;
    const unsigned long long prime = 1099511628211ULL;

    unsigned long long hash = offsetBasis;
    for (unsigned char byte : input) {
        hash ^= byte;
        hash *= prime;
    }

    return hash;
}

}  // namespace

std::string randomHex(std::size_t length) {
    static std::mt19937 generator(static_cast<unsigned int>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count()
    ));
    static const char* hexDigits = "0123456789ABCDEF";
    std::uniform_int_distribution<int> distribution(0, 15);

    std::string output;
    output.reserve(length);

    for (std::size_t index = 0; index < length; ++index) {
        output.push_back(hexDigits[distribution(generator)]);
    }

    return output;
}

std::string deterministicHex(const std::string& seed, std::size_t length) {
    std::ostringstream output;
    std::size_t counter = 0;

    while (output.str().size() < length) {
        const unsigned long long hash = fnv1a64(seed + "#" + std::to_string(counter));
        output << std::uppercase << std::hex << std::setw(16) << std::setfill('0') << hash;
        ++counter;
    }

    return output.str().substr(0, length);
}

std::string truncateMiddle(const std::string& text, std::size_t prefixLength, std::size_t suffixLength) {
    if (text.size() <= prefixLength + suffixLength + 3) {
        return text;
    }

    return text.substr(0, prefixLength) + "..." + text.substr(text.size() - suffixLength);
}

std::map<std::string, std::string> parseKeyValueTokens(
    const std::vector<std::string>& tokens,
    std::size_t startIndex
) {
    std::map<std::string, std::string> values;

    for (std::size_t index = startIndex; index < tokens.size(); ++index) {
        const std::size_t separatorPos = tokens[index].find('=');
        if (separatorPos == std::string::npos) {
            continue;
        }

        const std::string key = trim(tokens[index].substr(0, separatorPos));
        const std::string value = trim(tokens[index].substr(separatorPos + 1));
        if (!key.empty()) {
            values[toUpper(key)] = value;
        }
    }

    return values;
}

std::string currentTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t timestamp = std::chrono::system_clock::to_time_t(now);
    std::tm localTime = *std::localtime(&timestamp);

    std::ostringstream output;
    output << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return output.str();
}

void printTagged(const std::string& tag, const std::string& message, const std::string& color) {
    std::cout << color << "[" << tag << "]";
    if (!message.empty()) {
        std::cout << " " << message;
    }
    std::cout << ansi::RESET << '\n';
}

void sleepMillis(int milliseconds) {
#ifdef _WIN32
    Sleep(static_cast<DWORD>(milliseconds));
#else
    const auto start = std::clock();
    const auto delay = milliseconds * CLOCKS_PER_SEC / 1000;
    while ((std::clock() - start) < delay) {
    }
#endif
}
