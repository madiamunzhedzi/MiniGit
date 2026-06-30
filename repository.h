#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include <vector>
#include <map>

class Repository {
public:
    Repository();

    void init();
    void add(const std::string& filename);
    void commit(const std::string& message);
    void log() const;
    void checkout(const std::string& target);
    void branch(const std::string& branchName);
    void merge(const std::string& branchName);
    void diff(const std::string& filename) const;

private:
    static const std::string ROOT_DIR;       // ".minigit"
    static const std::string COMMITS_DIR;    // ".minigit/commits"
    static const std::string BRANCHES_DIR;   // ".minigit/branches"
    static const std::string STAGING_DIR;    // ".minigit/staging"
    static const std::string HEAD_FILE;      // ".minigit/HEAD.txt"

    bool isInitialized() const;

    // Resolves HEAD to a commit id, following a branch ref if HEAD points at one.
    std::string resolveHead() const;

    // Returns true if HEAD currently points at a branch (vs. a detached commit).
    bool headIsBranch() const;

    std::string currentBranchName() const;

    // Reads a branch file's commit id. Empty string if branch has no commits yet.
    std::string branchCommit(const std::string& branchName) const;
    void setBranchCommit(const std::string& branchName, const std::string& commitId) const;

    // Commit metadata stored as simple key:value lines in
    // .minigit/commits/<id>/metadata.txt
    struct CommitMeta {
        std::string id;
        std::string message;
        std::string timestamp;
        std::string parent; // empty if root commit
        std::vector<std::string> files;
    };

    CommitMeta readCommitMeta(const std::string& commitId) const;
    void writeCommitMeta(const CommitMeta& meta) const;

    // Copies all currently staged files into a new commit's snapshot directory.
    std::vector<std::string> snapshotStagedFiles(const std::string& commitId) const;

    // Restores all files from a commit snapshot into the working directory.
    void restoreSnapshot(const std::string& commitId) const;

    std::vector<std::string> stagedFiles() const;
};

#endif // REPOSITORY_H
