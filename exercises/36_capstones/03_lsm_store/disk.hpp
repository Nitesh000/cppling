// A real disk, and a simulated one that can lose power. You don't edit this file.
#pragma once

#include <fcntl.h>
#include <unistd.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

// Files with simple names in one folder. Reading a missing file gives "".
class Disk {
public:
    virtual ~Disk() = default;
    virtual std::vector<std::string> list() const = 0;  // sorted by name
    virtual std::size_t size(const std::string& file) const = 0;
    virtual std::string read(const std::string& file, std::size_t offset, std::size_t length) const = 0;
    std::string read_all(const std::string& file) const { return read(file, 0, size(file)); }

    // Creates the file if necessary. Fast, but NOT safe: the data waits in the
    // memory of the operating system. After a power cut all of it, a part of
    // it, or nothing is there.
    virtual void append(const std::string& file, std::string_view data) = 0;
    // Slow. After it returns, everything appended so far is safe.
    virtual void sync(const std::string& file) = 0;
    // These happen completely or not at all, and are safe at once.
    virtual void truncate(const std::string& file, std::size_t size) = 0;
    virtual void rename(const std::string& from, const std::string& to) = 0;  // replaces `to`
    virtual void remove(const std::string& file) = 0;                         // missing is fine
};

struct PowerCut {};  // thrown by SimDisk

class SimDisk : public Disk {
public:
    int operations = 0;                  // changes to the disk so far
    int cut_at = -1;                     // lose power before the operation with this number
    mutable std::size_t bytes_read = 0;

    std::vector<std::string> list() const override {
        std::vector<std::string> out;
        for (const auto& [name, file] : files_) out.push_back(name);
        return out;
    }
    std::size_t size(const std::string& file) const override {
        auto it = files_.find(file);
        return it == files_.end() ? 0 : it->second.data.size();
    }
    std::string read(const std::string& file, std::size_t offset, std::size_t length) const override {
        auto it = files_.find(file);
        if (it == files_.end() || offset > it->second.data.size()) return "";
        auto out = it->second.data.substr(offset, length);
        bytes_read += out.size();
        return out;
    }
    void append(const std::string& file, std::string_view data) override {
        step();
        files_[file].data += data;
    }
    void sync(const std::string& file) override {
        step();
        files_[file].safe = files_[file].data.size();
    }
    void truncate(const std::string& file, std::size_t size) override {
        step();
        auto& f = files_[file];
        f.data.resize(std::min(size, f.data.size()));
        f.safe = std::min(f.safe, f.data.size());
    }
    void rename(const std::string& from, const std::string& to) override {
        step();
        if (!files_.contains(from)) throw std::runtime_error("rename: there is no file " + from);
        files_[to] = std::exchange(files_[from], {});
        files_.erase(from);
    }
    void remove(const std::string& file) override {
        step();
        files_.erase(file);
    }

    // What is on the disk after the power comes back. Of the data that wasn't
    // synced, a part survives: keep = 0 nothing, 100 everything.
    void power_cut(std::size_t keep) {
        for (auto& [name, file] : files_) {
            file.data.resize(file.safe + (file.data.size() - file.safe) * keep / 100);
            file.safe = file.data.size();
        }
        cut_at = -1;
    }

private:
    struct File {
        std::string data;
        std::size_t safe = 0;
    };
    std::map<std::string, File> files_;

    void step() {
        if (operations == cut_at) throw PowerCut{};
        ++operations;
    }
};

class RealDisk : public Disk {
public:
    explicit RealDisk(std::filesystem::path folder) : folder_(std::move(folder)) { std::filesystem::create_directories(folder_); }

    std::vector<std::string> list() const override {
        std::vector<std::string> out;
        for (const auto& entry : std::filesystem::directory_iterator(folder_)) out.push_back(entry.path().filename().string());
        std::ranges::sort(out);
        return out;
    }
    std::size_t size(const std::string& file) const override {
        std::error_code missing;
        const auto n = std::filesystem::file_size(folder_ / file, missing);
        return missing ? 0 : static_cast<std::size_t>(n);
    }
    std::string read(const std::string& file, std::size_t offset, std::size_t length) const override {
        std::ifstream in(folder_ / file, std::ios::binary);
        std::string out(length, '\0');
        in.seekg(static_cast<std::streamoff>(offset));
        in.read(out.data(), static_cast<std::streamsize>(length));
        out.resize(static_cast<std::size_t>(std::max<std::streamsize>(in.gcount(), 0)));
        return out;
    }
    void append(const std::string& file, std::string_view data) override {
        std::ofstream out(folder_ / file, std::ios::binary | std::ios::app);
        out << data;
        if (!out.flush()) throw std::runtime_error("cannot write " + file);
    }
    void sync(const std::string& file) override { sync_path(folder_ / file); }
    void truncate(const std::string& file, std::size_t size) override {
        std::filesystem::resize_file(folder_ / file, size);
        sync(file);
    }
    void rename(const std::string& from, const std::string& to) override {
        std::filesystem::rename(folder_ / from, folder_ / to);
        sync_path(folder_);  // the names in a folder must be synced as well
    }
    void remove(const std::string& file) override {
        std::filesystem::remove(folder_ / file);
        sync_path(folder_);
    }

private:
    std::filesystem::path folder_;

    static void sync_path(const std::filesystem::path& path) {
        const int fd = ::open(path.c_str(), O_RDONLY);
        if (fd < 0) return;  // no such file: nothing to make safe
        const int result = ::fsync(fd);
        ::close(fd);
        if (result != 0) throw std::runtime_error("fsync failed for " + path.string());
    }
};
