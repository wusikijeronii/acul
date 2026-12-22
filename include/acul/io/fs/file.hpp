#pragma once

#include <oneapi/tbb/blocked_range.h>
#include <oneapi/tbb/parallel_for.h>
#include "../../assert.hpp"
#include "../../enum.hpp"
#include "../../op_result.hpp"
#include "../../string/utils.hpp"
#include "../../vector.hpp"
#include "../path.hpp"
#include "cstdio.hpp"

#ifdef _WIN32
    #include <windows.h>
#else
    #include <fcntl.h>
    #include <string.h>
    #include <sys/mman.h>
    #include <sys/stat.h>
    #include <sys/types.h>
    #include <unistd.h>
#endif

namespace acul
{
    using fd_lock = u64;
    inline constexpr fd_lock invalid_fd_lock = static_cast<fd_lock>(-1);
} // namespace acul

namespace acul::fs
{
    class file_stream_base
    {
    public:
        virtual ~file_stream_base() = default;
        file_stream_base(const file_stream_base &) = delete;
        file_stream_base &operator=(const file_stream_base &) = delete;

        const char *data() const noexcept { return _data; }
        size_t size() const noexcept { return _size; }

    protected:
        file_stream_base() noexcept = default;
        const char *_data = nullptr;
        size_t _size = 0u;
    };

    class memory_file : public file_stream_base
    {
    public:
        using deleter = void (*)(void *, size_t) noexcept;

        template <class T>
        memory_file(vector<T> &&buffer, deleter destroy) noexcept : _destroy(destroy)
        {
            _size = buffer.size() * sizeof(T);
            _data = reinterpret_cast<const char *>(buffer.release());
        }

        ~memory_file() override
        {
            if (_data) _destroy(data(), _size);
        }

        using file_stream_base::data;
        char *data() noexcept { return const_cast<char *>(_data); }

    private:
        deleter _destroy;
    };

    /** Read-only mapping. The source must not be modified or truncated while it is mapped. */
    class mapped_file : public file_stream_base
    {
    public:
        mapped_file() noexcept = default;
        ~mapped_file() noexcept override { close(); }
        mapped_file(const mapped_file &) = delete;
        mapped_file &operator=(const mapped_file &) = delete;

        mapped_file(mapped_file &&other) noexcept
        {
            _data = other._data;
            _size = other._size;
            other._data = nullptr;
            other._size = 0u;
        }
        mapped_file &operator=(mapped_file &&other) noexcept
        {
            if (this != &other)
            {
                close();
                _data = other._data;
                _size = other._size;
                other._data = nullptr;
                other._size = 0u;
            }
            return *this;
        }

        ACUL_EXPORT op_result open(const string &filename);
        ACUL_EXPORT void close() noexcept;
    };

    /**
     * @brief Checks if a file or directory exists at the given path.
     *
     * This function determines the existence of a file or directory by checking
     * the file attributes on Windows or calling stat on Unix-based systems.
     *
     * @param path The path of the file or directory to check.
     * @return True if the file or directory exists, false otherwise.
     */

    inline bool exists(const char *path) noexcept
    {
        if (!path || !*path) return false;
#ifdef _WIN32
        try
        {
            const u16string wide = utf8_to_utf16(path);
            return GetFileAttributesW(reinterpret_cast<LPCWSTR>(wide.c_str())) != INVALID_FILE_ATTRIBUTES;
        }
        catch (...)
        {
            return false;
        }
#else
        struct stat buffer;
        return (stat(path, &buffer) == 0);
#endif
    }

    ACUL_EXPORT bool is_directory(const char *path) noexcept;

    /**
     * @brief Tries to acquire an exclusive, non-blocking lock on a file.
     *
     * The file is created if it does not exist. The returned descriptor owns
     * the lock. The caller must retain it as long as the lock is needed and pass
     * it to unlock_file() to release it.
     * The operating system also releases the descriptor when the process exits.
     *
     * On Linux the lock is advisory, so all cooperating processes must use file
     * locking as well.
     *
     * @param filename Path to the file used as a lock.
     * @return An owning descriptor if the lock was acquired, invalid_fd_lock if it
     * is already held or the file could not be opened or locked.
     */
    ACUL_EXPORT fd_lock lock_file(const string &filename);

    /**
     * @brief Releases a file lock and closes its descriptor.
     *
     * @param id Descriptor returned by lock_file(). It must not be reused after
     * this call.
     * @return True if the lock was released and the descriptor was closed.
     */
    ACUL_EXPORT bool unlock_file(fd_lock id) noexcept;

    /**
     * @brief Checks whether another lock holder has exclusively locked a file.
     *
     * The check is non-blocking and does not retain a lock. The file is created
     * if it does not exist.
     *
     * @param filename Path to the file used as a lock.
     * @return True if an exclusive lock is currently held, false otherwise.
     */
    ACUL_EXPORT bool is_file_locked(const string &filename);

    /**
     * @brief Opens a file in binary read mode and returns its size.
     * @param filename Path to the file to open.
     * @param fd FILE pointer to store the opened file descriptor.
     * @return Size of the file in bytes.
     */
    ACUL_EXPORT size_t read_binary_fd(const string &filename, FILE *&fd);

    ACUL_EXPORT bool get_executable_path(char *buffer, size_t buffer_size) noexcept;

    inline bool get_executable_directory(char *buffer, size_t buffer_size) noexcept
    {
        if (!get_executable_path(buffer, buffer_size)) return false;
        size_t len = strnlen(buffer, buffer_size);
        size_t pos = find_last_of(buffer, len, ACUL_PATH_SEPARATOR);
        if (pos != string::npos) buffer[pos] = '\0';
        return true;
    }

    ACUL_EXPORT path get_executable_directory() noexcept;

    ACUL_EXPORT path get_module_directory() noexcept;

    /// Reads the entire file without encoding or line-ending conversion. Empty files are valid.
    ACUL_EXPORT bool read_text(const string &filename, string &text);
    ACUL_EXPORT bool write_text(const string &filename, string_view text);

    /**
     * @brief Reads a file as binary buffer
     * @param filename The name of the file to read.
     * @param buffer A reference to a variable to store the data.
     * @return Success if the file was successfully read, error otherwise.
     **/
    ACUL_EXPORT bool read_binary(const string &filename, vector<char> &buffer);

    /**
     * @brief Reads a virtual file as binary buffer.
     * Needs for files wihtout tellg access (/proc/<PID>/task for example)
     * @param filename The name of the file to read.
     * @param buffer A reference to a variable to store the data.
     * @return Success if the file was successfully read, error otherwise.
     **/
    ACUL_EXPORT bool read_virtual(const string &filename, vector<char> &buffer);

    /**
     * @brief Writes a binary buffer to a file
     * @param filename The name of the file to write.
     * @param buffer The data to write.
     * @param size The size of the data.
     * @return Success if the file was successfully written, error otherwise.
     **/
    ACUL_EXPORT bool write_binary(const string &filename, const char *buffer, size_t size);

    /**
     * Reads a file in blocks and processes it using a callback function.
     * @param filename The name of the file to read.
     * @param callback The callback function that will be called with the processed file data.
     * @return op_state::success if the file was successfully read and processed,
     * op_state::error otherwise.
     */

    ACUL_EXPORT op_result read_by_block(const string &filename, unique_function<void(char *, size_t)> callback);

    /**
     * Writes data to a file in blocks.
     *
     * @param filename The name of the file to write to.
     * @param buffer A pointer to the data to write.
     * @param block_size The size of each block to write.
     * @return Returns op_result
     * otherwise.
     */
    ACUL_EXPORT op_result write_by_block(const acul::string &filename, const char *buffer, size_t block_size);

    /**
     * @brief Copy a file from source path to destination path.
     *
     * @param src The source path of the file to be copied.
     * @param dst The destination path where the file will be copied.
     * @param overwrite If true, the destination file will be overwritten if it already exists.
     * @return Returns a status code indicating the success or failure of the copy operation.
     */
    ACUL_EXPORT op_result copy_file(const char *src, const char *dst, bool overwrite) noexcept;

    /**
     * @brief Creates a directory at the specified path.
     *
     * @param path The path of the directory to be created.
     * @return Returns a status code indicating the success or failure of the directory creation operation.
     */
    ACUL_EXPORT op_result create_directory(const char *path);
    /// Create missing parent directories as well. Paths use UTF-8.
    ACUL_EXPORT op_result create_directories(const string &path);
    /// Atomically replace a file on the same filesystem.
    ACUL_EXPORT op_result replace_file(const string &source, const string &destination);

    /// Remove an empty directory, or its entire contents when force is true.
    /// Recursive removal deletes links encountered inside the tree without following them.
    ACUL_EXPORT op_result remove_directory(const char *path, bool force = false);

    ACUL_EXPORT op_result remove_file(const char *path);
    struct file_search_flag_bits
    {
        enum enum_type : u8
        {
            include_directories = 0x01,
            recursive = 0x02,
            regular_files_only = 0x04,
            follow_symlinks = 0x08
        };
        using flag_bitmask = acul::true_type;
    };
    using file_search_flags = flags<file_search_flag_bits>;

    class file_iterator;
    ACUL_EXPORT file_iterator list_files(const string &base_path, file_search_flags flags = {});

    namespace detail
    {
        struct file_end
        {
        };
        class file_cursor;
    } // namespace detail

    // Single-pass directory traversal. Paths retain the base path's relative or absolute form.
    // Recursive traversal skips inaccessible descendants and never revisits a directory on its current path.
    class file_iterator
    {
    public:
        ACUL_EXPORT ~file_iterator();
        file_iterator(const file_iterator &) = delete;
        file_iterator &operator=(const file_iterator &) = delete;

        explicit operator bool() const noexcept { return !_current.empty(); }
        const string &operator*() const noexcept { return _current; }
        ACUL_EXPORT file_iterator &operator++();
        const op_result &result() const noexcept { return _result; }

        detail::file_cursor begin() noexcept;
        detail::file_end end() const noexcept { return {}; }

    private:
        friend ACUL_EXPORT file_iterator list_files(const string &base_path, file_search_flags flags);
        explicit file_iterator(const string &base_path, file_search_flags options);
        struct traversal;
        traversal *_walk = nullptr;
        string _current;
        op_result _result = make_op_success();
    };

    namespace detail
    {
        class file_cursor
        {
        public:
            explicit file_cursor(file_iterator &files) noexcept : _files(files) {}
            const string &operator*() const noexcept { return *_files; }
            file_cursor &operator++()
            {
                ++_files;
                return *this;
            }
            bool operator==(file_end) const noexcept { return !_files; }

        private:
            file_iterator &_files;
        };
    } // namespace detail

    inline detail::file_cursor file_iterator::begin() noexcept { return detail::file_cursor(*this); }

#ifdef ACUL_ZSTD_ENABLE
    /**
     * @brief Compresses the given data using zstd.
     *
     * This function compresses the provided data buffer using the zstd compression
     * algorithm.
     *
     * @param data Pointer to the data buffer to be compressed.
     * @param size The size of the data buffer.
     * @param compressed The resulting compressed data will be stored in this
     * vector.
     * @param quality The compression quality level, which can be in the range [1,
     * 22]. Typically, values from 1 to 12 are used. A value of 1 results in the
     * fastest compression speed (but less compression), while a value of 22
     * provides maximum compression (at the cost of speed).
     * @return Returns the op result
     */
    ACUL_EXPORT op_result compress(const char *data, size_t size, vector<char> &compressed, int quality);

    /**
     * @brief Decompresses the given data using zstd.
     *
     * This function decompresses the provided compressed data buffer using the zstd
     * decompression algorithm.
     *
     * @param data Pointer to the compressed data buffer.
     * @param size The size of the compressed data buffer.
     * @param decompressed The resulting decompressed data will be stored in this
     * vector.
     * @return Returns the op result
     */
    ACUL_EXPORT op_result decompressed_size(const char *data, size_t size, size_t &result);
    ACUL_EXPORT op_result decompress(const char *data, size_t size, vector<char> &decompressed);
    /// Decompress into a vector already resized to the exact decoded size.
    ACUL_EXPORT op_result decompress(const char *data, size_t size, vector<char> &decompressed, size_t decompressed_size);
#endif

} // namespace acul::fs
