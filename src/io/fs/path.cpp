#include <acul/io/fs/path.hpp>
#include <acul/string/utils.hpp>

namespace acul::fs
{
    path get_module_directory() noexcept
    try
    {
#ifdef _WIN32
        HMODULE hModule = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(&get_module_directory), &hModule))
            return {};

        constexpr DWORD max_path_capacity = 32768;
        vector<wchar_t> filename(MAX_PATH);
        for (;;)
        {
            const auto capacity = static_cast<DWORD>(filename.size());
            const DWORD length = GetModuleFileNameW(hModule, filename.data(), capacity);
            if (length == 0) return {};
            if (length < capacity)
            {
                const u16string full_path(reinterpret_cast<const c16 *>(filename.data()), length);
                return path(utf16_to_utf8(full_path)).parent_path();
            }
            if (capacity == max_path_capacity) return {};
            const DWORD next_capacity = capacity * 2;
            filename.resize(next_capacity < max_path_capacity ? next_capacity : max_path_capacity);
        }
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
