#ifndef UTILS_H
#define UTILS_H

#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace ansi {
extern const std::string RESET;
extern const std::string RED;
extern const std::string GREEN;
extern const std::string YELLOW;
extern const std::string BLUE;
extern const std::string CYAN;
extern const std::string MAGENTA;
extern const std::string BOLD;
}

class Logger {
public:
    explicit Logger(const std::string& filename = "log.txt");
    void log(const std::string& level, const std::string& message);

private:
    std::ofstream file_;
};

std::string trim(const std::string& text);
std::vector<std::string> split(const std::string& line);
std::string toUpper(std::string text);
std::string join(const std::vector<std::string>& items, const std::string& separator);
std::string randomHex(std::size_t length);
std::string deterministicHex(const std::string& seed, std::size_t length);
std::string truncateMiddle(const std::string& text, std::size_t prefixLength = 8, std::size_t suffixLength = 6);
std::map<std::string, std::string> parseKeyValueTokens(
    const std::vector<std::string>& tokens,
    std::size_t startIndex
);
std::string currentTimestamp();
void printTagged(const std::string& tag, const std::string& message, const std::string& color = "");
void sleepMillis(int milliseconds);

#endif
