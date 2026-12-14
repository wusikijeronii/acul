#include <acul/cstring.hpp>
#include <acul/environment.hpp>
#include <acul/functional/unique_function.hpp>
#include <acul/io/fs/file.hpp>
#include <acul/io/path.hpp>
#include <acul/string/string_view_pool.hpp>
#include <acul/string/utils.hpp>
#include <acul/utility.hpp>
#include <acul/vector.hpp>

void test_file()
{
    using namespace acul::fs;
    using namespace acul;

    string output_dir = acul::getenv("TEST_OUTPUT_DIR");
    ACUL_ASSERT(!output_dir.empty());

    path data = path(output_dir);
    const path module_dir = get_module_directory();
    ACUL_ASSERT(!module_dir.empty() && is_directory(module_dir.str().c_str()));

    const auto text_path = (data / "utf8-\xd1\x82\xd0\xb5\xd1\x81\xd1\x82.txt").str();
    const string contents("one\r\n\0two", 9);
    string restored;
    ACUL_ASSERT(write_text(text_path, contents));
    ACUL_ASSERT(read_text(text_path, restored) && restored == contents);
    auto *fd = acul::fopen(text_path.c_str(), "rb");
    ACUL_ASSERT(fd && acul::fseek(fd, -3, SEEK_END) == 0 && acul::ftell(fd) == 6);
    ACUL_ASSERT(acul::fclose(fd) == 0);
    ACUL_ASSERT(write_text(text_path, {}));
    ACUL_ASSERT(read_text(text_path, restored) && restored.empty());
    vector<char> empty_bytes(1);
    ACUL_ASSERT(read_binary(text_path, empty_bytes) && empty_bytes.empty());
    ACUL_ASSERT(remove_file(text_path.c_str()).success());
    ACUL_ASSERT(!read_text(text_path, restored));

    // --- file lock
    auto lock_filename = data / "application.lock";
    ACUL_ASSERT(!is_file_locked(lock_filename));
    fd_lock lock_id = lock_file(lock_filename);
    ACUL_ASSERT(lock_id != invalid_fd_lock);
    ACUL_ASSERT(is_file_locked(lock_filename));
    ACUL_ASSERT(lock_file(lock_filename) == invalid_fd_lock);
    ACUL_ASSERT(unlock_file(lock_id));
    ACUL_ASSERT(!is_file_locked(lock_filename));

    // --- write_binary
    const char *text = "Hello\nWorld\nTest\n";
    auto filename = data / "test_file.txt";
    bool write_ok = write_binary(filename, text, strlen(text));
    ACUL_ASSERT(write_ok);
    ACUL_ASSERT(exists(filename.str().c_str()));

    // --- read_binary
    vector<char> buffer;
    ACUL_ASSERT(read_binary(filename, buffer));
    ACUL_ASSERT(!buffer.empty());
    ACUL_ASSERT(strncmp(buffer.data(), text, buffer.size()) == 0);

    // --- persistent read-only mapping and move ownership
    {
        mapped_file source;
        ACUL_ASSERT(source.open(filename).success());
        ACUL_ASSERT(source.size() == buffer.size());
        ACUL_ASSERT(acul::memcmp(source.data(), buffer.data(), source.size()) == 0);
        const char *mapped_data = source.data();
        mapped_file moved(acul::move(source));
        ACUL_ASSERT(source.data() == nullptr && source.size() == 0u);
        ACUL_ASSERT(moved.data() == mapped_data);
        source = acul::move(moved);
        ACUL_ASSERT(moved.data() == nullptr && moved.size() == 0u);
        ACUL_ASSERT(acul::memcmp(source.data(), text, source.size()) == 0);
        source.close();
        source.close();
        ACUL_ASSERT(source.data() == nullptr && source.size() == 0u);
        ACUL_ASSERT(!source.open(data / "missing-map-source.bin").success());
        ACUL_ASSERT(source.data() == nullptr && source.size() == 0u);

        const auto empty_file = data / "empty-map-source.bin";
        ACUL_ASSERT(write_binary(empty_file, "", 0u));
        ACUL_ASSERT(source.open(empty_file).success());
        ACUL_ASSERT(source.data() == nullptr && source.size() == 0u);
        source.close();
        ACUL_ASSERT(remove_file(empty_file.str().c_str()).success());
    }

    // UTF-8 paths, recursive creation and atomic replacement of an existing file.
    const path unicode_parent = data / "профиль-🧪";
    const path unicode_dir = unicode_parent / "nested";
    ACUL_ASSERT(create_directories(unicode_dir.str()).success());
    ACUL_ASSERT(create_directories(unicode_dir.str()).success());
    const path source = unicode_dir / "новый.bin", destination = unicode_dir / "данные.bin";
    ACUL_ASSERT(write_binary(source.str(), "new", 3));
    ACUL_ASSERT(write_binary(destination.str(), "old", 3));
    ACUL_ASSERT(replace_file(source.str(), destination.str()).success());
    ACUL_ASSERT(!exists(source.str().c_str()) && exists(destination.str().c_str()));
    vector<char> unicode_bytes;
    ACUL_ASSERT(read_binary(destination.str(), unicode_bytes));
    ACUL_ASSERT(unicode_bytes.size() == 3 && acul::memcmp(unicode_bytes.data(), "new", 3) == 0);
    ACUL_ASSERT(!create_directories((destination / "child").str()).success());
    ACUL_ASSERT(!replace_file(source.str(), destination.str()).success());
    ACUL_ASSERT(read_binary(destination.str(), unicode_bytes) && unicode_bytes.size() == 3);
    ACUL_ASSERT(remove_file(destination.str().c_str()).success());
    ACUL_ASSERT(remove_directory(unicode_dir.str().c_str()).success());
    ACUL_ASSERT(remove_directory(unicode_parent.str().c_str()).success());

#ifndef _WIN32
    const string literal_parent = data.str() + "/linux\\name";
    const string literal_child = literal_parent + "/nested";
    ACUL_ASSERT(create_directories(literal_child).success());
    ACUL_ASSERT(is_directory(literal_child.c_str()));
    ACUL_ASSERT(remove_directory(literal_child.c_str()).success());
    ACUL_ASSERT(remove_directory(literal_parent.c_str()).success());
#endif

    // --- fill_line_buffer
    string_view_pool<char> pool;
    pool.reserve(256);
    fill_line_buffer(buffer.data(), buffer.size(), pool);
    ACUL_ASSERT(pool.size() == 3);

    // --- read_by_block
    string dst;
    auto read_by_block_result = read_by_block(filename, [&dst](char *line, size_t size) { dst = string(line, size); });
    ACUL_ASSERT(read_by_block_result.success());
    ACUL_ASSERT(!dst.empty());

    // --- write_by_block
    ACUL_ASSERT(!write_by_block(filename, "different contents", 0).success());
    vector<char> unchanged;
    ACUL_ASSERT(read_binary(filename, unchanged));
    ACUL_ASSERT(unchanged.size() == buffer.size() && acul::memcmp(unchanged.data(), text, unchanged.size()) == 0);

    path copy_file = data / "copy_file.txt";
    auto block_written = write_by_block(copy_file, text, 4);
    ACUL_ASSERT(block_written.success());
    ACUL_ASSERT(exists(copy_file.str().c_str()));

    // --- copy
    path copy_file2 = data / "copy_file2.txt";
    op_result copy_result = fs::copy_file(copy_file.str().c_str(), copy_file2.str().c_str(), true);
    ACUL_ASSERT(copy_result.success());
    ACUL_ASSERT(exists(copy_file2.str().c_str()));

#ifndef _WIN32
    const string source_path = copy_file.str();
    const string alias = (data / "copy_file_link.txt").str();
    ACUL_ASSERT(link(source_path.c_str(), alias.c_str()) == 0);
    ACUL_ASSERT(!fs::copy_file(source_path.c_str(), source_path.c_str(), true).success());
    ACUL_ASSERT(!fs::copy_file(source_path.c_str(), alias.c_str(), true).success());
    ACUL_ASSERT(read_binary(source_path, unchanged));
    ACUL_ASSERT(unchanged.size() == buffer.size() && acul::memcmp(unchanged.data(), text, unchanged.size()) == 0);
    ACUL_ASSERT(remove_file(alias.c_str()).success());
#endif

    // --- file_iterator
    {
        auto files = list_files(".");
        ACUL_ASSERT(files.result().success() && files);
        auto start = files.begin();
        const auto end = files.end();
        ACUL_ASSERT(start != end && !path(*start).is_absolute());
    }

    const path listing_dir = data / "listing_directory";
    ACUL_ASSERT(create_directory(listing_dir.str().c_str()).success());
    const path nested_file = listing_dir / "nested.txt";
    ACUL_ASSERT(write_binary(nested_file.str(), "x", 1));
#ifndef _WIN32
    const path link_file = listing_dir / "link.txt";
    const path link_dir = listing_dir / "loop";
    ACUL_ASSERT(symlink("nested.txt", link_file.str().c_str()) == 0);
    ACUL_ASSERT(symlink(".", link_dir.str().c_str()) == 0);
#endif

    for (const auto &file : list_files(data.str())) ACUL_ASSERT(!is_directory(file.c_str()));
    bool found_directory = false;
    for (const auto &file : list_files(data.str(), file_search_flag_bits::include_directories))
        if (path(file) == listing_dir) found_directory = true;
    ACUL_ASSERT(found_directory);

    file_search_flags recursive_files = file_search_flag_bits::recursive;
    recursive_files |= file_search_flag_bits::regular_files_only;
    bool found_nested = false;
    for (const auto &file : list_files(data.str(), recursive_files))
    {
        const path entry(file);
        ACUL_ASSERT(entry != listing_dir);
#ifndef _WIN32
        ACUL_ASSERT(entry != link_file && entry != link_dir);
#endif
        if (entry == nested_file) found_nested = true;
    }
    ACUL_ASSERT(found_nested);

#ifndef _WIN32
    size_t matches = 0;
    auto followed_files = recursive_files;
    followed_files |= file_search_flag_bits::follow_symlinks;
    for (const auto &file : list_files(listing_dir.str(), followed_files))
    {
        ACUL_ASSERT(path(file) == nested_file || path(file) == link_file);
        ACUL_ASSERT(++matches <= 2);
    }
    ACUL_ASSERT(matches == 2);
    ACUL_ASSERT(remove_file(link_file.str().c_str()).success());
    ACUL_ASSERT(remove_file(link_dir.str().c_str()).success());
#endif
    ACUL_ASSERT(remove_file(nested_file.str().c_str()).success());
    ACUL_ASSERT(remove_directory(listing_dir.str().c_str()).success());
    const auto missing = list_files(listing_dir.str());
    ACUL_ASSERT(!missing.result().success() && !missing);

    // --- remove_file
    ACUL_ASSERT(remove_file(copy_file2.str().c_str()).success());
    ACUL_ASSERT(!exists(copy_file2.str().c_str()));

#ifdef ACUL_ZSTD_ENABLE

    // --- compress / decompress
    vector<char> compressed;
    vector<char> decompressed;

    auto compress_ok = compress(buffer.data(), buffer.size(), compressed, 3);
    ACUL_ASSERT(compress_ok.success());
    ACUL_ASSERT(!compressed.empty());

    size_t decoded_size = 0;
    auto header = decompressed_size(compressed.data(), compressed.size(), decoded_size);
    ACUL_ASSERT(header.success() && decoded_size == buffer.size());
    auto unprepared = decompress(compressed.data(), compressed.size(), decompressed, decoded_size);
    ACUL_ASSERT(!unprepared.success() && decompressed.empty());
    decompressed.resize(decoded_size + 1);
    auto mismatch = decompress(compressed.data(), compressed.size(), decompressed, decoded_size + 1);
    ACUL_ASSERT(!mismatch.success() && decompressed.empty());
    decompressed.resize(decoded_size);
    auto prepared = decompress(compressed.data(), compressed.size(), decompressed, decoded_size);
    ACUL_ASSERT(prepared.success() && memcmp(buffer.data(), decompressed.data(), decoded_size) == 0);
    decompressed.clear();
    auto decompress_ok = decompress(compressed.data(), compressed.size(), decompressed);
    ACUL_ASSERT(decompress_ok.success());
    ACUL_ASSERT(decompressed.size() == buffer.size());
    ACUL_ASSERT(memcmp(buffer.data(), decompressed.data(), buffer.size()) == 0);
#endif

    // Create directory
    auto dp = data / "test_dir";
    auto state = create_directory(dp.str().c_str());
    ACUL_ASSERT(state.success());
    ACUL_ASSERT(exists(dp.str().c_str()));

    // --- clean
    remove_file(filename.str().c_str());
    remove_file(copy_file.str().c_str());
    remove_file(lock_filename.str().c_str());
    ACUL_ASSERT(remove_directory(dp.str().c_str()).success());
    ACUL_ASSERT(!exists(dp.str().c_str()));
}
