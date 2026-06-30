#include "utils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <sys/stat.h>
#include <cerrno>
#include <cstring>
#include <filesystem>

namespace fs = std::filesystem;

#if defined(_WIN32)
    #include <direct.h>
    #define MKDIR(path) _mkdir(path)
#else
    #include <sys/stat.h>
    #include <sys/types.h>
    #define MKDIR(path) mkdir(path, 0755)
#endif

namespace utils {

std::string currentTimestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tmStruct{};
#if defined(_WIN32)
    localtime_s(&tmStruct, &t);
#else
    localtime_r(&t, &tmStruct);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmStruct, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string hashString(const std::string& data) {
    // djb2 hash algorithm - simple and fast, not cryptographically secure.
    // Sufficient for generating commit/file identifiers in this educational tool.
    unsigned long hash1 = 5381;
    unsigned long hash2 = 52711;
    for (unsigned char c : data) {
        hash1 = ((hash1 << 5) + hash1) + c; // hash1 * 33 + c
        hash2 = ((hash2 << 5) + hash2) + c;
    }
    std::ostringstream oss;
    oss << std::hex << std::setfill('0') << std::setw(8) << hash1
        << std::hex << std::setfill('0') << std::setw(8) << hash2;
    return oss.str();
}

std::string hashFile(const std::string& path) {
    std::string content;
    if (!readFile(path, content)) {
        return "";
    }
    return hashString(content);
}

bool readFile(const std::string& path, std::string& outContent) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return false;
    std::ostringstream ss;
    ss << file.rdbuf();
    outContent = ss.str();
    return true;
}

bool writeFile(const std::string& path, const std::string& content) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;
    file << content;
    return true;
}

bool copyFile(const std::string& src, const std::string& dst) {
    std::string content;
    if (!readFile(src, content)) return false;
    return writeFile(dst, content);
}

bool pathExists(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0;
}

bool makeDir(const std::string& path) {
    if (pathExists(path)) return true;
    // Create parent directories recursively
    std::string parent = path;
    size_t pos = parent.find_last_of("/\\");
    if (pos != std::string::npos) {
        std::string parentDir = parent.substr(0, pos);
        if (!parentDir.empty() && !pathExists(parentDir)) {
            makeDir(parentDir);
        }
    }
    int result = MKDIR(path.c_str());
    return result == 0 || errno == EEXIST;
}

std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> tokens;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, delim)) {
        tokens.push_back(item);
    }
    return tokens;
}

std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string shortId(const std::string& fullHash) {
    return fullHash.substr(0, 8);
}

std::vector<std::string> listFiles(const std::string& dirPath) {
    std::vector<std::string> files;
    if (!pathExists(dirPath)) return files;
    for (const auto& entry : fs::directory_iterator(dirPath)) {
        if (entry.is_regular_file()) {
            files.push_back(entry.path().filename().string());
        }
    }
    return files;
}

std::string extractMessage(const std::string& rawArgs) {
    // Expects something like: -m "Initial commit"
    size_t firstQuote = rawArgs.find('"');
    if (firstQuote == std::string::npos) {
        // No quotes - just trim and return whatever follows -m
        std::string s = rawArgs;
        size_t mPos = s.find("-m");
        if (mPos != std::string::npos) {
            s = s.substr(mPos + 2);
        }
        return trim(s);
    }
    size_t lastQuote = rawArgs.find('"', firstQuote + 1);
    if (lastQuote == std::string::npos) {
        return trim(rawArgs.substr(firstQuote + 1));
    }
    return rawArgs.substr(firstQuote + 1, lastQuote - firstQuote - 1);
}

} // namespace utils
