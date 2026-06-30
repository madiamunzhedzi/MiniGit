#include "repository.h"
#include "utils.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>

const std::string Repository::ROOT_DIR = ".minigit";
const std::string Repository::COMMITS_DIR = ".minigit/commits";
const std::string Repository::BRANCHES_DIR = ".minigit/branches";
const std::string Repository::STAGING_DIR = ".minigit/staging";
const std::string Repository::HEAD_FILE = ".minigit/HEAD.txt";

Repository::Repository() {}

bool Repository::isInitialized() const {
    return utils::pathExists(ROOT_DIR);
}

void Repository::init() {
    if (isInitialized()) {
        std::cout << "Repository already initialized.\n";
        return;
    }
    utils::makeDir(ROOT_DIR);
    utils::makeDir(COMMITS_DIR);
    utils::makeDir(BRANCHES_DIR);
    utils::makeDir(STAGING_DIR);

    // Create the default "main" branch with no commits yet.
    setBranchCommit("main", "");
    utils::writeFile(HEAD_FILE, "ref: main");

    std::cout << "Repository initialized.\n";
}

void Repository::add(const std::string& filename) {
    if (!isInitialized()) {
        std::cout << "Not a MiniGit repository. Run 'init' first.\n";
        return;
    }
    if (!utils::pathExists(filename)) {
        std::cout << "File '" << filename << "' does not exist.\n";
        return;
    }
    std::string dest = STAGING_DIR + "/" + filename;
    if (!utils::copyFile(filename, dest)) {
        std::cout << "Failed to stage '" << filename << "'.\n";
        return;
    }
    std::cout << "File '" << filename << "' staged for commit.\n";
}

std::vector<std::string> Repository::stagedFiles() const {
    return utils::listFiles(STAGING_DIR);
}

bool Repository::headIsBranch() const {
    std::string head;
    utils::readFile(HEAD_FILE, head);
    return head.rfind("ref:", 0) == 0;
}

std::string Repository::currentBranchName() const {
    std::string head;
    utils::readFile(HEAD_FILE, head);
    if (head.rfind("ref:", 0) == 0) {
        return utils::trim(head.substr(4));
    }
    return "";
}

std::string Repository::resolveHead() const {
    std::string head;
    utils::readFile(HEAD_FILE, head);
    head = utils::trim(head);
    if (head.rfind("ref:", 0) == 0) {
        std::string branchName = utils::trim(head.substr(4));
        return branchCommit(branchName);
    }
    return head; // detached HEAD: stores a commit id directly
}

std::string Repository::branchCommit(const std::string& branchName) const {
    std::string content;
    if (!utils::readFile(BRANCHES_DIR + "/" + branchName + ".txt", content)) {
        return "";
    }
    return utils::trim(content);
}

void Repository::setBranchCommit(const std::string& branchName, const std::string& commitId) const {
    utils::writeFile(BRANCHES_DIR + "/" + branchName + ".txt", commitId);
}

Repository::CommitMeta Repository::readCommitMeta(const std::string& commitId) const {
    CommitMeta meta;
    meta.id = commitId;
    std::string content;
    utils::readFile(COMMITS_DIR + "/" + commitId + "/metadata.txt", content);
    for (const auto& line : utils::split(content, '\n')) {
        if (line.rfind("message:", 0) == 0) {
            meta.message = line.substr(8);
        } else if (line.rfind("timestamp:", 0) == 0) {
            meta.timestamp = line.substr(10);
        } else if (line.rfind("parent:", 0) == 0) {
            meta.parent = line.substr(7);
        } else if (line.rfind("file:", 0) == 0) {
            meta.files.push_back(line.substr(5));
        }
    }
    return meta;
}

void Repository::writeCommitMeta(const CommitMeta& meta) const {
    std::ostringstream oss;
    oss << "message:" << meta.message << "\n";
    oss << "timestamp:" << meta.timestamp << "\n";
    oss << "parent:" << meta.parent << "\n";
    for (const auto& f : meta.files) {
        oss << "file:" << f << "\n";
    }
    utils::writeFile(COMMITS_DIR + "/" + meta.id + "/metadata.txt", oss.str());
}

std::vector<std::string> Repository::snapshotStagedFiles(const std::string& commitId) const {
    std::string snapshotDir = COMMITS_DIR + "/" + commitId + "/files";
    utils::makeDir(snapshotDir);
    std::vector<std::string> files = stagedFiles();
    for (const auto& f : files) {
        utils::copyFile(STAGING_DIR + "/" + f, snapshotDir + "/" + f);
    }
    return files;
}

void Repository::commit(const std::string& message) {
    if (!isInitialized()) {
        std::cout << "Not a MiniGit repository. Run 'init' first.\n";
        return;
    }
    std::vector<std::string> staged = stagedFiles();
    if (staged.empty()) {
        std::cout << "Nothing staged for commit. Use 'add <filename>' first.\n";
        return;
    }

    std::string parentId = resolveHead();
    std::string timestamp = utils::currentTimestamp();

    // Commit id derived from content + timestamp + parent for uniqueness.
    std::string seed = parentId + timestamp + message;
    for (const auto& f : staged) seed += f;
    std::string commitId = utils::shortId(utils::hashString(seed));

    utils::makeDir(COMMITS_DIR + "/" + commitId);
    std::vector<std::string> files = snapshotStagedFiles(commitId);

    CommitMeta meta;
    meta.id = commitId;
    meta.message = message;
    meta.timestamp = timestamp;
    meta.parent = parentId;
    meta.files = files;
    writeCommitMeta(meta);

    // Advance the current branch (or detached HEAD) to the new commit.
    if (headIsBranch()) {
        setBranchCommit(currentBranchName(), commitId);
    } else {
        utils::writeFile(HEAD_FILE, commitId);
    }

    std::cout << "Commit " << commitId << " created.\n";
}

void Repository::log() const {
    if (!isInitialized()) {
        std::cout << "Not a MiniGit repository. Run 'init' first.\n";
        return;
    }
    std::string current = resolveHead();
    if (current.empty()) {
        std::cout << "No commits yet.\n";
        return;
    }
    while (!current.empty()) {
        CommitMeta meta = readCommitMeta(current);
        std::cout << "Commit ID: " << meta.id << "\n";
        std::cout << "Message: " << meta.message << "\n";
        std::cout << "Date: " << meta.timestamp << "\n\n";
        current = meta.parent;
    }
}

void Repository::checkout(const std::string& target) {
    if (!isInitialized()) {
        std::cout << "Not a MiniGit repository. Run 'init' first.\n";
        return;
    }
    // Is it a branch?
    if (utils::pathExists(BRANCHES_DIR + "/" + target + ".txt")) {
        std::string commitId = branchCommit(target);
        if (!commitId.empty()) {
            restoreSnapshot(commitId);
        }
        utils::writeFile(HEAD_FILE, "ref: " + target);
        std::cout << "Switched to branch '" << target << "'.\n";
        return;
    }
    // Otherwise treat as a commit id.
    if (utils::pathExists(COMMITS_DIR + "/" + target)) {
        restoreSnapshot(target);
        utils::writeFile(HEAD_FILE, target); // detached HEAD
        std::cout << "Switched to commit '" << target << "' (detached HEAD).\n";
        return;
    }
    std::cout << "No such branch or commit: '" << target << "'.\n";
}

void Repository::restoreSnapshot(const std::string& commitId) const {
    CommitMeta meta = readCommitMeta(commitId);
    std::string snapshotDir = COMMITS_DIR + "/" + commitId + "/files";
    for (const auto& f : meta.files) {
        utils::copyFile(snapshotDir + "/" + f, f);
    }
}

void Repository::branch(const std::string& branchName) {
    if (!isInitialized()) {
        std::cout << "Not a MiniGit repository. Run 'init' first.\n";
        return;
    }
    if (utils::pathExists(BRANCHES_DIR + "/" + branchName + ".txt")) {
        std::cout << "Branch '" << branchName << "' already exists.\n";
        return;
    }
    std::string current = resolveHead();
    setBranchCommit(branchName, current);
    std::cout << "Branch '" << branchName << "' created.\n";
}

void Repository::merge(const std::string& branchName) {
    if (!isInitialized()) {
        std::cout << "Not a MiniGit repository. Run 'init' first.\n";
        return;
    }
    if (!utils::pathExists(BRANCHES_DIR + "/" + branchName + ".txt")) {
        std::cout << "Branch '" << branchName << "' does not exist.\n";
        return;
    }
    if (!headIsBranch()) {
        std::cout << "Cannot merge while in detached HEAD state. Checkout a branch first.\n";
        return;
    }

    std::string currentBranch = currentBranchName();
    std::string currentCommit = branchCommit(currentBranch);
    std::string otherCommit = branchCommit(branchName);

    if (otherCommit.empty()) {
        std::cout << "Branch '" << branchName << "' has no commits to merge.\n";
        return;
    }

    // Fast-forward case: current branch has no commits yet, or other branch's
    // history simply extends past the current commit.
    if (currentCommit.empty()) {
        setBranchCommit(currentBranch, otherCommit);
        restoreSnapshot(otherCommit);
        std::cout << "Fast-forward merge: '" << currentBranch << "' now points to "
                  << otherCommit << ".\n";
        return;
    }

    // Check if currentCommit is an ancestor of otherCommit (fast-forward).
    std::string walker = otherCommit;
    bool isAncestor = false;
    while (!walker.empty()) {
        if (walker == currentCommit) { isAncestor = true; break; }
        walker = readCommitMeta(walker).parent;
    }
    if (isAncestor) {
        setBranchCommit(currentBranch, otherCommit);
        restoreSnapshot(otherCommit);
        std::cout << "Fast-forward merge: '" << currentBranch << "' now points to "
                  << otherCommit << ".\n";
        return;
    }

    // Otherwise, this is a divergent history. This simplified MiniGit does not
    // implement true three-way merging with conflict markers; it flags the
    // divergence and lets the user resolve it manually rather than silently
    // overwriting files.
    std::cout << "Cannot auto-merge: branches '" << currentBranch << "' and '"
              << branchName << "' have diverged.\n";
    std::cout << "Manual merge required. Files from '" << branchName
              << "' (commit " << otherCommit << ") were NOT applied.\n";
    std::cout << "Tip: inspect both commits with 'log' and 'diff', then "
                 "manually reconcile and commit.\n";
}

void Repository::diff(const std::string& filename) const {
    if (!isInitialized()) {
        std::cout << "Not a MiniGit repository. Run 'init' first.\n";
        return;
    }
    std::string current = resolveHead();
    if (current.empty()) {
        std::cout << "No commits yet to diff against.\n";
        return;
    }
    CommitMeta meta = readCommitMeta(current);

    std::vector<std::string> targets;
    if (filename.empty()) {
        targets = meta.files;
    } else {
        targets.push_back(filename);
    }

    for (const auto& f : targets) {
        std::string committedPath = COMMITS_DIR + "/" + current + "/files/" + f;
        std::string committedContent, workingContent;
        bool hasCommitted = utils::readFile(committedPath, committedContent);
        bool hasWorking = utils::readFile(f, workingContent);

        if (!hasCommitted) {
            std::cout << "'" << f << "': not present in last commit.\n";
            continue;
        }
        if (!hasWorking) {
            std::cout << "'" << f << "': deleted from working directory.\n";
            continue;
        }
        if (committedContent == workingContent) {
            std::cout << "'" << f << "': no changes.\n";
            continue;
        }

        std::vector<std::string> oldLines = utils::split(committedContent, '\n');
        std::vector<std::string> newLines = utils::split(workingContent, '\n');
        std::cout << "--- " << f << " (last commit)\n";
        std::cout << "+++ " << f << " (working directory)\n";

        size_t maxLines = std::max(oldLines.size(), newLines.size());
        for (size_t i = 0; i < maxLines; ++i) {
            std::string oldLine = i < oldLines.size() ? oldLines[i] : "";
            std::string newLine = i < newLines.size() ? newLines[i] : "";
            if (oldLine != newLine) {
                if (i < oldLines.size()) std::cout << "- " << oldLine << "\n";
                if (i < newLines.size()) std::cout << "+ " << newLine << "\n";
            }
        }
    }
}
