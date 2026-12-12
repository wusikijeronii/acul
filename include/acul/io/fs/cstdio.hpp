#pragma once

#include <stdio.h>
#include "../../assert.hpp"
#include "../../scalars.hpp"
#ifndef _WIN32
    #include <sys/types.h>
#endif

namespace acul
{
    using ::fclose;
    using ::fflush;
#ifdef _WIN32
    ACUL_EXPORT FILE *fopen(const char *filename, const char *mode);
#else
    using ::fopen;
#endif
    using ::feof;
    using ::ferror;
    using ::fprintf;
    using ::fputs;
    using ::fread;
    using ::fwrite;
    using ::printf;
    using ::puts;
    using ::tmpfile;

    inline int fseek(FILE *fd, i64 offset, int origin)
    {
        ACUL_ASSERT(fd);
#ifdef _WIN32
        return _fseeki64(fd, offset, origin);
#else
        return fseeko(fd, static_cast<off_t>(offset), origin);
#endif
    }

    inline i64 ftell(FILE *fd)
    {
        ACUL_ASSERT(fd);
#ifdef _WIN32
        return _ftelli64(fd);
#else
        return static_cast<i64>(ftello(fd));
#endif
    }
} // namespace acul
