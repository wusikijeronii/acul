#include <acul/io/fs/file.hpp>
#include <acul/io/path.hpp>
#include <acul/log.hpp>
#include <acul/memory/unique_ptr.hpp>
#include <acul/utility.hpp>
#ifdef ACUL_ZSTD_ENABLE
    #include <zstd.h>
    #include <zstd_errors.h>
#endif
#include "directory_cursor.hpp"

#define FILE_READ_STREAM_CHUNK_SIZE 4096

#ifdef _WIN32
namespace acul
{
    FILE *fopen(const char *filename, const char *mode)
    {
        const auto wide_path = utf8_to_utf16(filename);
        const auto wide_mode = utf8_to_utf16(mode);
        return _wfopen(reinterpret_cast<const wchar_t *>(wide_path.c_str()),
                       reinterpret_cast<const wchar_t *>(wide_mode.c_str()));
    }
} // namespace acul
#endif

namespace acul::fs
{
    struct file_iterator::traversal
    {
        file_search_flags options;
        vector<detail::directory_cursor> stack;

        int open(const string &path)
        {
            const bool identify =
                (options & file_search_flag_bits::recursive) && (options & file_search_flag_bits::follow_symlinks);
            detail::directory_cursor directory;
            if (const int error = directory.open(path, identify)) return error;
            if (identify)
                for (const auto &parent : stack)
                    if (parent.volume == directory.volume && parent.id == directory.id) return 0;
            stack.push_back(acul::move(directory));
            return 0;
        }
    };

    file_iterator list_files(const string &base_path, file_search_flags flags)
    {
        return file_iterator(base_path, flags);
    }

    file_iterator::file_iterator(const string &base_path, file_search_flags options)
    {
        auto walk = acul::make_unique<traversal>();
        walk->options = options;
        if (const int error = walk->open(base_path))
        {
            _result = make_op_error(ACUL_OP_READ_ERROR, error);
            return;
        }
        _walk = walk.get();
        ++*this;
        walk.release();
    }

    file_iterator::~file_iterator()
    {
        if (_walk) acul::release(_walk);
    }

    file_iterator &file_iterator::operator++()
    {
        _current.clear();
        if (!_walk) return *this;
        const auto options = _walk->options;
        const bool follow_links = bool(options & file_search_flag_bits::follow_symlinks);
        string path;
        while (!_walk->stack.empty())
        {
            detail::directory_entry_type type;
            if (!_walk->stack.back().next(path, type, follow_links))
            {
                _walk->stack.pop_back();
                continue;
            }
            if (type == detail::directory_entry_type::directory)
            {
                if (options & file_search_flag_bits::recursive) _walk->open(path);
                if (!(options & file_search_flag_bits::include_directories)) continue;
            }
            else if ((options & file_search_flag_bits::regular_files_only) &&
                     type != detail::directory_entry_type::regular)
                continue;
            _current = acul::move(path);
            break;
        }
        return *this;
    }

    size_t read_binary_fd(const string &filename, FILE *&fd)
    {
        fd = acul::fopen(filename.c_str(), "rb");
        if (!fd) return 0;
        if (acul::fseek(fd, 0, SEEK_END) != 0)
        {
            fclose(fd);
            fd = nullptr;
            return 0;
        }
        const i64 file_size = acul::ftell(fd);
        if (file_size < 0 || acul::fseek(fd, 0, SEEK_SET) != 0)
        {
            fclose(fd);
            fd = nullptr;
            return 0;
        }
        return static_cast<size_t>(file_size);
    }

    template <class Buffer> static bool read_file(const string &filename, Buffer &buffer)
    {
        FILE *fd;
        const size_t size = read_binary_fd(filename, fd);
        if (!fd) return false;
        try
        {
            buffer.resize(size);
        }
        catch (...)
        {
            fclose(fd);
            throw;
        }
        const bool ok = buffer.size() == size && (!size || fread(buffer.data(), 1, size, fd) == size);
        return fclose(fd) == 0 && ok;
    }

    bool read_binary(const string &filename, vector<char> &buffer) { return read_file(filename, buffer); }

    bool read_text(const string &filename, string &text) { return read_file(filename, text); }

    bool write_text(const string &filename, string_view text)
    {
        return write_binary(filename, text.data(), text.size());
    }

    bool read_virtual(const string &filename, vector<char> &buffer)
    {
        FILE *file = acul::fopen(filename.c_str(), "rb");
        if (!file) return false;

        char chunk[FILE_READ_STREAM_CHUNK_SIZE];

        while (true)
        {
            size_t n = fread(chunk, 1, FILE_READ_STREAM_CHUNK_SIZE, file);
            if (n > 0) buffer.insert(buffer.end(), chunk, chunk + n);

            if (n < FILE_READ_STREAM_CHUNK_SIZE)
            {
                if (feof(file)) break;
                if (ferror(file))
                {
                    fclose(file);
                    return false;
                }
            }
        }

        fclose(file);
        return true;
    }

    bool write_binary(const string &filename, const char *buffer, size_t size)
    {
        FILE *file = acul::fopen(filename.c_str(), "wb");
        if (!file) return false;
        const bool written = (!size || fwrite(buffer, 1, size, file) == size) && fflush(file) == 0;
        return fclose(file) == 0 && written;
    }

    op_result create_directories(const string &name)
    {
        if (name.empty()) return make_op_error(ACUL_OP_INVALID_SIZE);
        if (is_directory(name.c_str())) return make_op_success();
#ifdef _WIN32
        const path parent = path(name).parent_path();
        const string parent_name = parent.str();
        if (!parent_name.empty() && parent_name != name) ACUL_TRY(create_directories(parent_name));
#else
        size_t end = name.size();
        while (end > 0 && name[end - 1] == '/') --end;
        const size_t separator = find_last_of(name.c_str(), end, '/');
        if (separator != string::npos && separator > 0)
            ACUL_TRY(create_directories(name.substr(0, separator)));
#endif
        return create_directory(name.c_str());
    }

#ifdef ACUL_ZSTD_ENABLE
    op_result compress(const char *data, size_t size, vector<char> &compressed, int quality)
    {
        size_t const max_compressed_size = ZSTD_compressBound(size);
        compressed.resize(max_compressed_size);

        size_t const compressed_size = ZSTD_compress(compressed.data(), max_compressed_size, data, size, quality);

        if (ZSTD_isError(compressed_size))
        {
            compressed.clear();
            return make_op_error(ACUL_OP_COMPRESS_ERROR, ZSTD_getErrorCode(compressed_size));
        }

        compressed.resize(compressed_size);
        return make_op_success();
    }

    op_result decompressed_size(const char *data, size_t size, size_t &result)
    {
        size_t decompressed_size = ZSTD_getFrameContentSize(data, size);
        if (decompressed_size == 0) return make_op_error(ACUL_OP_INVALID_SIZE, ACUL_OP_CODE_SIZE_ZERO);
        if (decompressed_size == ZSTD_CONTENTSIZE_ERROR)
            return make_op_error(ACUL_OP_INVALID_SIZE, ACUL_OP_CODE_SIZE_ERROR);
        if (decompressed_size == ZSTD_CONTENTSIZE_UNKNOWN)
            return make_op_error(ACUL_OP_INVALID_SIZE, ACUL_OP_CODE_SIZE_UNKNOWN);

        result = decompressed_size;
        return make_op_success();
    }

    op_result decompress(const char *data, size_t size, vector<char> &decompressed)
    {
        size_t decompressed_size;
        ACUL_TRY(fs::decompressed_size(data, size, decompressed_size));
        decompressed.resize(decompressed_size);
        return decompress(data, size, decompressed, decompressed_size);
    }

    op_result decompress(const char *data, size_t size, vector<char> &decompressed, size_t decompressed_size)
    {
        if (decompressed.size() != decompressed_size)
            return make_op_error(ACUL_OP_INVALID_SIZE, ACUL_OP_CODE_SIZE_ERROR);
        size_t const actual_decompressed_size = ZSTD_decompress(decompressed.data(), decompressed_size, data, size);

        if (ZSTD_isError(actual_decompressed_size))
        {
            decompressed.clear();
            return make_op_error(ACUL_OP_DECOMPRESS_ERROR, ZSTD_getErrorCode(actual_decompressed_size));
        }
        if (actual_decompressed_size != decompressed_size)
        {
            decompressed.clear();
            return make_op_error(ACUL_OP_INVALID_SIZE, ACUL_OP_CODE_SIZE_ERROR);
        }

        return make_op_success();
    }
#endif

} // namespace acul::fs
