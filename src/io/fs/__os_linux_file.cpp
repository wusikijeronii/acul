#include <acul/algorithm.hpp>
#include <acul/functional/unique_function.hpp>
#include <acul/io/fs/file.hpp>
#include <acul/string/string.hpp>
#include <acul/utility.hpp>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "directory_cursor.hpp"

namespace acul::fs::detail
{
    directory_cursor::directory_cursor(directory_cursor &&other) noexcept
        : prefix(acul::move(other.prefix)),
          volume(other.volume),
          id(other.id),
          handle(acul::exchange(other.handle, nullptr))
    {
    }

    directory_cursor::~directory_cursor()
    {
        if (handle) closedir(handle);
    }

    int directory_cursor::open(const string &path, bool identify)
    {
        handle = opendir(path.c_str());
        if (!handle) return errno;
        if (identify)
        {
            struct stat info;
            if (fstat(dirfd(handle), &info) != 0) return errno;
            volume = info.st_dev;
            id = info.st_ino;
        }
        prefix = path;
        if (prefix.back() != '/') prefix += '/';
        return 0;
    }

    bool directory_cursor::next(string &path, directory_entry_type &type, bool follow_links)
    {
        while (const auto *entry = readdir(handle))
        {
            const char *name = entry->d_name;
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
            auto kind = entry->d_type;
            if (kind == DT_UNKNOWN)
            {
                struct stat info;
                if (fstatat(dirfd(handle), name, &info, AT_SYMLINK_NOFOLLOW) != 0) continue;
                if (S_ISDIR(info.st_mode)) kind = DT_DIR;
                else if (S_ISREG(info.st_mode)) kind = DT_REG;
                else if (S_ISLNK(info.st_mode)) kind = DT_LNK;
            }
            if (kind == DT_LNK && follow_links)
            {
                struct stat info;
                if (fstatat(dirfd(handle), name, &info, 0) != 0) continue;
                if (S_ISDIR(info.st_mode)) kind = DT_DIR;
                else if (S_ISREG(info.st_mode)) kind = DT_REG;
            }
            type = kind == DT_DIR   ? directory_entry_type::directory
                   : kind == DT_REG ? directory_entry_type::regular
                                    : directory_entry_type::other;
            path = prefix + name;
            return true;
        }
        return false;
    }
} // namespace acul::fs::detail

namespace acul::fs
{
    namespace
    {
        int open_lock_file(const string &filename)
        {
            if (filename.empty()) return -1;
            return open(filename.c_str(), O_RDWR | O_CREAT, 0644);
        }

        int write_all(int fd, const char *buffer, size_t size)
        {
            while (size > 0)
            {
                const size_t count = acul::min(size, static_cast<size_t>(SSIZE_MAX));
                const ssize_t written = write(fd, buffer, count);
                if (written < 0 && errno == EINTR) continue;
                if (written <= 0) return written < 0 ? errno : EIO;
                buffer += written;
                size -= static_cast<size_t>(written);
            }
            return 0;
        }

        int prepare_copy_destination(int src_fd, int dst_fd)
        {
            struct stat source, destination;
            if (fstat(src_fd, &source) != 0 || fstat(dst_fd, &destination) != 0) return errno;
            if (source.st_dev == destination.st_dev && source.st_ino == destination.st_ino) return EINVAL;
            if (S_ISREG(destination.st_mode) && ftruncate(dst_fd, 0) != 0) return errno;
            return 0;
        }
    } // namespace

    bool is_directory(const char *path) noexcept
    {
        if (!path || !*path) return false;
        struct stat st;
        return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
    }

    fd_lock lock_file(const string &filename)
    {
        const int fd = open_lock_file(filename);
        if (fd < 0) return invalid_fd_lock;

        if (flock(fd, LOCK_EX | LOCK_NB) != 0)
        {
            close(fd);
            return invalid_fd_lock;
        }

        return static_cast<fd_lock>(fd);
    }

    bool unlock_file(fd_lock id) noexcept
    {
        if (id == invalid_fd_lock || id > static_cast<fd_lock>(acul::numeric_limits<int>::max())) return false;

        const int fd = static_cast<int>(id);
        const bool unlocked = flock(fd, LOCK_UN) == 0;
        const bool closed = close(fd) == 0;
        return unlocked && closed;
    }

    bool is_file_locked(const string &filename)
    {
        const int fd = open_lock_file(filename);
        if (fd < 0) return false;

        if (flock(fd, LOCK_EX | LOCK_NB) == 0)
        {
            flock(fd, LOCK_UN);
            close(fd);
            return false;
        }

        const bool locked = errno == EWOULDBLOCK || errno == EAGAIN;
        close(fd);
        return locked;
    }

    op_result write_by_block(const string &filename, const char *buffer, size_t block_size)
    {
        if (block_size == 0) return make_op_error(ACUL_OP_INVALID_SIZE);
        int fd = open(filename.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) return make_op_error(ACUL_OP_WRITE_ERROR, errno);

        size_t remaining = null_terminated_length(buffer);
        while (remaining > 0)
        {
            const size_t size = acul::min(remaining, block_size);
            const int error = write_all(fd, buffer, size);
            if (error != 0)
            {
                close(fd);
                return make_op_error(ACUL_OP_WRITE_ERROR, error);
            }
            buffer += size;
            remaining -= size;
        }

        if (close(fd) != 0) return make_op_error(ACUL_OP_WRITE_ERROR, errno);
        return make_op_success();
    }

    op_result copy_file(const char *src, const char *dst, bool overwrite) noexcept
    {
        int src_fd = open(src, O_RDONLY);
        if (src_fd < 0) return make_op_error(ACUL_OP_READ_ERROR, errno);

        const int flags = O_WRONLY | O_CREAT | (overwrite ? 0 : O_EXCL);

        int dst_fd = open(dst, flags, 0644);
        if (dst_fd < 0)
        {
            int err = errno;
            close(src_fd);

            if (!overwrite && err == EEXIST) return op_result(ACUL_OP_SUCCESS, ACUL_OP_DOMAIN, ACUL_OP_CODE_SKIPPED);

            return make_op_error(ACUL_OP_WRITE_ERROR, err);
        }

        if (overwrite)
        {
            const int error = prepare_copy_destination(src_fd, dst_fd);
            if (error != 0)
            {
                close(src_fd);
                close(dst_fd);
                return make_op_error(ACUL_OP_WRITE_ERROR, error);
            }
        }

        char buffer[4096];
        ssize_t bytes_read;
        while ((bytes_read = read(src_fd, buffer, sizeof(buffer))) != 0)
        {
            if (bytes_read < 0)
            {
                const int error = errno;
                if (error == EINTR) continue;
                close(src_fd);
                close(dst_fd);
                return make_op_error(ACUL_OP_READ_ERROR, error);
            }
            const int error = write_all(dst_fd, buffer, static_cast<size_t>(bytes_read));
            if (error != 0)
            {
                close(src_fd);
                close(dst_fd);
                return make_op_error(ACUL_OP_WRITE_ERROR, error);
            }
        }

        close(src_fd);
        if (close(dst_fd) != 0) return make_op_error(ACUL_OP_WRITE_ERROR, errno);
        return make_op_success();
    }

    op_result create_directory(const char *path)
    {
        if (mkdir(path, 0755) == 0) return make_op_success();

        int error = errno;
        if (error == EEXIST)
        {
            struct stat st;
            if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
                return op_result(ACUL_OP_SUCCESS, ACUL_OP_DOMAIN, ACUL_OP_CODE_SKIPPED);
        }

        return make_op_error(ACUL_OP_WRITE_ERROR, error);
    }

    op_result remove_file(const char *path)
    {
        return unlink(path) == 0 ? make_op_success() : make_op_error(ACUL_OP_DELETE_ERROR, errno);
    }

    op_result replace_file(const string &source, const string &destination)
    {
        return rename(source.c_str(), destination.c_str()) == 0 ? make_op_success()
                                                                : make_op_error(ACUL_OP_WRITE_ERROR, errno);
    }

    static int clear_directory(int fd)
    {
        DIR *dir = fdopendir(fd);
        if (!dir)
        {
            const int error = errno;
            close(fd);
            return error;
        }
        int error = 0;
        while (!error)
        {
            errno = 0;
            const auto *entry = readdir(dir);
            if (!entry)
            {
                error = errno;
                break;
            }
            const char *name = entry->d_name;
            if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
            if (unlinkat(fd, name, 0) == 0) continue;
            if (errno != EISDIR && errno != EPERM) { error = errno; break; }
            const int child = openat(fd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
            if (child < 0) { error = errno; break; }
            error = clear_directory(child);
            if (!error && unlinkat(fd, name, AT_REMOVEDIR) != 0) error = errno;
        }
        closedir(dir);
        return error;
    }

    op_result remove_directory(const char *path, bool force)
    {
        if (force)
        {
            string root(path);
            while (root.size() > 1 && root.back() == '/') root.pop_back();
            const int fd = open(root.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
            if (fd < 0) return make_op_error(ACUL_OP_DELETE_ERROR, errno);
            const int error = clear_directory(fd);
            if (error) return make_op_error(ACUL_OP_DELETE_ERROR, error);
        }
        return rmdir(path) == 0 ? make_op_success() : make_op_error(ACUL_OP_DELETE_ERROR, errno);
    }

    op_result mapped_file::open(const string &filename)
    {
        close();
        const int fd = ::open(filename.c_str(), O_RDONLY | O_CLOEXEC);
        if (fd < 0) return make_op_error(ACUL_OP_READ_ERROR, errno);
        struct stat info;
        if (fstat(fd, &info) != 0)
        {
            const int error = errno;
            ::close(fd);
            return make_op_error(ACUL_OP_INVALID_SIZE, error);
        }
        if (!S_ISREG(info.st_mode) || info.st_size < 0)
        {
            ::close(fd);
            return make_op_error(ACUL_OP_INVALID_SIZE);
        }
        if (info.st_size == 0)
        {
            ::close(fd);
            return make_op_success();
        }
        const size_t length = static_cast<size_t>(info.st_size);
        void *bytes = mmap(nullptr, length, PROT_READ, MAP_PRIVATE, fd, 0);
        const int error = errno;
        ::close(fd);
        if (bytes == MAP_FAILED) return make_op_error(ACUL_OP_MAP_ERROR, error);
        _data = static_cast<const char *>(bytes);
        _size = length;
        return make_op_success();
    }

    void mapped_file::close() noexcept
    {
        if (_data) munmap(const_cast<char *>(_data), _size);
        _data = nullptr;
        _size = 0u;
    }

    op_result read_by_block(const string &filename, unique_function<void(char *, size_t)> callback)
    {
        mapped_file mapping;
        ACUL_TRY(mapping.open(filename));
        if (mapping.size() == 0u) return make_op_success();
        try
        {
            callback(const_cast<char *>(mapping.data()), mapping.size());
        }
        catch (...)
        {
            return make_op_error(ACUL_OP_ERROR_GENERIC);
        }
        return make_op_success();
    }
} // namespace acul::fs
