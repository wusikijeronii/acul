#include <acul/io/fs/file.hpp>
#include <acul/string/utils.hpp>

namespace acul::fs
{
#ifdef _WIN32
    static string module_filename(HMODULE module)
    {
        constexpr DWORD max_path_capacity = 32768;
        vector<wchar_t> filename(MAX_PATH);
        for (;;)
        {
            const auto capacity = static_cast<DWORD>(filename.size());
            const DWORD length = GetModuleFileNameW(module, filename.data(), capacity);
            if (length == 0) return {};
            if (length < capacity)
            {
                const u16string full_path(reinterpret_cast<const c16 *>(filename.data()), length);
                return utf16_to_utf8(full_path);
            }
            if (capacity == max_path_capacity) return {};
            const DWORD next_capacity = capacity * 2;
            filename.resize(next_capacity < max_path_capacity ? next_capacity : max_path_capacity);
        }
    }
#endif

    bool get_executable_path(char *buffer, size_t buffer_size) noexcept
    {
        if (!buffer || buffer_size < 2) return false;
#ifdef _WIN32
        try
        {
            const auto filename = module_filename(nullptr);
            if (filename.empty() || filename.size() >= buffer_size) return false;
            memcpy(buffer, filename.c_str(), filename.size() + 1);
        }
        catch (...)
        {
            return false;
        }
#else
        const auto count = readlink("/proc/self/exe", buffer, buffer_size);
        if (count < 0 || static_cast<size_t>(count) >= buffer_size) return false;
        buffer[count] = '\0';
#endif
        return true;
    }

    path get_executable_directory() noexcept
    try
    {
#ifdef _WIN32
        return path(module_filename(nullptr)).parent_path();
#else
        char buffer[PATH_MAX];
        if (!get_executable_path(buffer, sizeof(buffer))) return {};
        return path(buffer).parent_path();
#endif
    }
    catch (...)
    {
        return {};
    }

    path get_module_directory() noexcept
    try
    {
#ifdef _WIN32
        HMODULE module = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(&get_module_directory), &module))
            return {};
        return path(module_filename(module)).parent_path();
#else
        Dl_info info{};
        if (!dladdr(reinterpret_cast<void *>(&get_module_directory), &info) || !info.dli_fname) return {};
        return path(info.dli_fname).parent_path();
#endif
    }
    catch (...)
    {
        return {};
    }
} // namespace acul::fs
