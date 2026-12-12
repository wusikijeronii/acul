#include <acul/assert.hpp>
#include <acul/io/fs/file.hpp>

void test_path_iterators()
{
    using namespace acul;

    path p("/usr/local/bin");

    auto it = p.begin();
    ACUL_ASSERT(it != p.end());
    ACUL_ASSERT(*it == "usr");

    ++it;
    ACUL_ASSERT(it != p.end());
    ACUL_ASSERT(*it == "local");

    ++it;
    ACUL_ASSERT(it != p.end());
    ACUL_ASSERT(*it == "bin");

    ++it;
    ACUL_ASSERT(it == p.end());
}

void test_construct()
{
    using namespace acul;

    path empty_path;
    ACUL_ASSERT(empty_path.empty());

    // UNIX absolute
    path unix_path("/usr/local/bin");
    ACUL_ASSERT(unix_path.is_absolute());
    ACUL_ASSERT(unix_path.is_unix_like());
    ACUL_ASSERT(unix_path.front() == "usr");
    ACUL_ASSERT(unix_path.back() == "bin");
    ACUL_ASSERT(unix_path.size() == 3);

    // Windows absolute
    path win_path("C:\\Program Files\\Test");
    ACUL_ASSERT(win_path.is_absolute());
    ACUL_ASSERT(!win_path.is_unix_like());
    ACUL_ASSERT(win_path.front() == "C");
    ACUL_ASSERT(win_path.back() == "Test");

    // Relative
    path rel_path("folder/subfolder/file.txt");
    ACUL_ASSERT(!rel_path.is_absolute());
    ACUL_ASSERT(rel_path.back() == "file.txt");

    // HTTP URL
    path http_path("http://example.com/resources/file.txt");
    ACUL_ASSERT(http_path.scheme() == "http");
    ACUL_ASSERT(http_path.front() == "example.com");
    ACUL_ASSERT(http_path.is_scheme_external());
    ACUL_ASSERT(http_path.back() == "file.txt");

    // External schemes must survive when the URL has no path separator after the host.
    path https_root("https://example.com");
    ACUL_ASSERT(https_root.scheme() == "https");
    ACUL_ASSERT(https_root.front() == "example.com");
    ACUL_ASSERT(https_root.str() == "https://example.com");
    path https_query("https://example.com?x=1");
    ACUL_ASSERT(https_query.scheme() == "https");
    ACUL_ASSERT(https_query.str() == "https://example.com?x=1");
    path http_port("http://localhost:8080");
    ACUL_ASSERT(http_port.scheme() == "http");
    ACUL_ASSERT(http_port.str() == "http://localhost:8080");

    // SMB URL
    path smb_path("smb://server/share/folder");
    ACUL_ASSERT(smb_path.scheme() == "smb");
    ACUL_ASSERT(smb_path.front() == "server");
    ACUL_ASSERT(smb_path.back() == "folder");

    // Parent path
    path parent = http_path.parent_path();
    ACUL_ASSERT(parent.back() == "resources");

    // Op
    path combined = rel_path / path("subfile.txt");
    ACUL_ASSERT(combined.back() == "subfile.txt");

    // Check
    acul::string rebuilt = unix_path.str();
    ACUL_ASSERT(rebuilt.find("usr") != acul::string::npos && rebuilt.find("bin") != acul::string::npos);
}

void test_path_comparison()
{
    using namespace acul;

    path p1("/usr/local/bin");
    path p2("/usr/local/bin");
    path p3("/usr/local/lib");

    ACUL_ASSERT(p1 == p2);
    ACUL_ASSERT(p1 != p3);
}

void test_path_helpers()
{
    using namespace acul;

    ACUL_ASSERT(get_extension(".gitignore").empty());
    ACUL_ASSERT(get_extension("dir.name/..").empty());
    ACUL_ASSERT(get_extension(".config.json") == path(".config.json").extension());
    ACUL_ASSERT(replace_extension("dir/.config", ".txt") == "dir/.config.txt");
    ACUL_ASSERT(get_filename("one/two\\three") == "three");
    ACUL_ASSERT(replace_filename("one/two\\three", "four") == "one/two\\four");
    ACUL_ASSERT(path().filename().empty());

    // get_extension
    string ext = get_extension("file.txt");
    ACUL_ASSERT(ext == ".txt");

    string no_ext = get_extension("/folder/file");
    ACUL_ASSERT(no_ext.empty());

    // get_filename
    string fname = get_filename("/folder/file.txt");
    ACUL_ASSERT(fname == "file.txt");

    string no_folder_fname = get_filename("file.txt");
    ACUL_ASSERT(no_folder_fname == "file.txt");

    // replace_filename
    string replaced = replace_filename("/folder/file.txt", "newfile.md");
    ACUL_ASSERT(replaced.find("newfile.md") != string::npos);
    ACUL_ASSERT(get_filename(replaced) == "newfile.md");

    // replace_filename with Windows separator
    string replaced_win = replace_filename("C:\\folder\\file.txt", "newfile.md");
    ACUL_ASSERT(replaced_win.find("newfile.md") != string::npos);
    ACUL_ASSERT(get_filename(replaced_win) == "newfile.md");

    // replace_extension
    string changed_ext = replace_extension("/folder/file.txt", ".md");
    ACUL_ASSERT(get_extension(changed_ext) == ".md");

    string append_ext = replace_extension("/folder/file", ".md");
    ACUL_ASSERT(get_extension(append_ext) == ".md");

    // get_executable_directory
    ACUL_ASSERT(!fs::get_executable_directory().empty());
}

void test_path()
{
    test_construct();
    test_path_comparison();
    test_path_iterators();
    test_path_helpers();
}