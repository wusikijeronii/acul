#pragma once

#include <stdlib.h>
#include "string/utils.hpp"

namespace acul
{
    using ::abort;

    /// Returns an owned UTF-8 value, or an empty string if the variable is unset.
    inline string getenv(const char *name)
    {
#ifdef _WIN32
        const auto key = utf8_to_utf16(name);
        const auto *value = _wgetenv(reinterpret_cast<const wchar_t *>(key.c_str()));
        return value ? utf16_to_utf8(reinterpret_cast<const char16_t *>(value)) : string{};
#else
        const auto *value = ::getenv(name);
        return value ? value : "";
#endif
    }
} // namespace acul
