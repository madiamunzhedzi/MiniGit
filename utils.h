#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

namespace utils {

// Returns current timestamp as "YYYY-MM-DD HH:MM:SS"
std::string currentTimestamp();

// Simple non-cryptographic hash (djb2) of a string, returned as hex string.
// Good enough for a learning VCS; NOT collision-resistant like SHA-1.
std::string hashString(const std::string& data);

// Hash the contents of a file on disk.
std::string hashFile(const std::string& path);

// Read entire file into a string. Returns false if file can't be opened.
bool readFile(const std::string& path, std::string& outContent);

// Write a string to a file (overwrites).
bool writeFile(const std::string& path, const std::string& content);

// Copy a file from src to dst, creating parent directories as needed.
bool copyFile(const std::string& src, const std::string& dst);

// Check if a path exists (file or directory).
bool pathExists(const std::string& path);

// Create a directory (and parents) if it doesn't exist.
bool makeDir(const std::string& path);

// Split a string by a delimiter character.
std::vector<std::string> split(const std::string& s, char delim);

// Trim leading/trailing whitespace.
std::string trim(const std::string& s);

// Generate a short commit id from a hash (first 8 chars).
std::string shortId(const std::string& fullHash);

// List all regular files in a directory (non-recursive).
std::vector<std::string> listFiles(const std::string& dirPath);

// Split a quoted commit message out of raw args, e.g. -m "Initial commit"
std::string extractMessage(const std::string& rawArgs);

} // namespace utils

#endif // UTILS_H
