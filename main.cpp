#include "repository.h"
#include "utils.h"
#include <iostream>
#include <string>

static void printHelp() {
    std::cout <<
        "Available commands:\n"
        "  init                          Initialize a new repository\n"
        "  add <filename>                Stage a file\n"
        "  commit -m \"<message>\"         Commit staged changes\n"
        "  log                           View commit history\n"
        "  checkout <commit_id|branch>   Switch to a commit or branch\n"
        "  branch <branch_name>          Create a new branch\n"
        "  merge <branch_name>           Merge a branch into the current one\n"
        "  diff [filename]               Show changes vs. last commit\n"
        "  help                          Show this message\n"
        "  exit                          Quit MiniGit\n";
}

int main() {
    Repository repo;
    std::string line;

    std::cout << "MiniGit - a minimal terminal version control system.\n";
    std::cout << "Type 'help' for a list of commands.\n";

    while (true) {
        std::cout << "\n> ";
        if (!std::getline(std::cin, line)) break;
        line = utils::trim(line);
        if (line.empty()) continue;

        // Split off the command word; keep the rest as raw args so
        // commit messages with spaces/quotes survive intact.
        size_t spacePos = line.find(' ');
        std::string command = spacePos == std::string::npos ? line : line.substr(0, spacePos);
        std::string rest = spacePos == std::string::npos ? "" : utils::trim(line.substr(spacePos + 1));

        if (command == "init") {
            repo.init();
        } else if (command == "add") {
            if (rest.empty()) {
                std::cout << "Usage: add <filename>\n";
            } else {
                repo.add(rest);
            }
        } else if (command == "commit") {
            std::string message = utils::extractMessage(rest);
            if (message.empty()) {
                std::cout << "Usage: commit -m \"<message>\"\n";
            } else {
                repo.commit(message);
            }
        } else if (command == "log") {
            repo.log();
        } else if (command == "checkout") {
            if (rest.empty()) {
                std::cout << "Usage: checkout <commit_id|branch_name>\n";
            } else {
                repo.checkout(rest);
            }
        } else if (command == "branch") {
            if (rest.empty()) {
                std::cout << "Usage: branch <branch_name>\n";
            } else {
                repo.branch(rest);
            }
        } else if (command == "merge") {
            if (rest.empty()) {
                std::cout << "Usage: merge <branch_name>\n";
            } else {
                repo.merge(rest);
            }
        } else if (command == "diff") {
            repo.diff(rest); // empty rest = diff all tracked files
        } else if (command == "help") {
            printHelp();
        } else if (command == "exit" || command == "quit") {
            break;
        } else {
            std::cout << "Unknown command: '" << command << "'. Type 'help' for options.\n";
        }
    }

    return 0;
}
