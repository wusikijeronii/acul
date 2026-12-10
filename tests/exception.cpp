#include <acul/assert.hpp>
#include <acul/exception/exception.hpp>
#include <acul/exception/utils.hpp>
#include <acul/string/sstream.hpp>
#include <acul/string/string.hpp>
#ifndef _WIN32
    #include <sys/wait.h>
#endif

using namespace acul;

void test_runtime_error()
{
    runtime_error err("Runtime error occurred");
    ACUL_ASSERT(string(err.what()) == "Runtime error occurred");
    ACUL_ASSERT(err.except_info.addresses_count == 0); // Check PROCESS_UNITTEST
}

void test_bad_alloc()
{
    bad_alloc alloc_ex(512);
    ACUL_ASSERT(strstr(alloc_ex.what(), "512") != nullptr);
}

void test_bad_cast()
{
    bad_cast cast_ex("Bad cast error");
    ACUL_ASSERT(string(cast_ex.what()) == "Bad cast error");
}

void test_out_of_range()
{
    out_of_range range_ex(10, 15);
    ACUL_ASSERT(strstr(range_ex.what(), "10") != nullptr);
    ACUL_ASSERT(strstr(range_ex.what(), "15") != nullptr);
}

void test_write_exception_info(runtime_error &err)
{
#ifdef _WIN32
    stringstream stream;
    EXCEPTION_RECORD fake_record = {};
    fake_record.ExceptionCode = EXCEPTION_ACCESS_VIOLATION;
    fake_record.ExceptionAddress = (void *)0xDEADBEEF;
    fake_record.NumberParameters = 2;
    fake_record.ExceptionInformation[0] = 1;
    fake_record.ExceptionInformation[1] = 0x12345678;

    write_exception_info(fake_record, stream);
    ACUL_ASSERT(!stream.str().empty());

    vector<char> buffer;
    ACUL_ASSERT(create_mini_dump(err.except_info.hProcess, err.except_info.hThread, fake_record,
                                 err.except_info.context, buffer));
    ACUL_ASSERT(!buffer.empty());
#else
    pid_t child = fork();
    ACUL_ASSERT(child >= 0);

    if (child == 0)
    {
        raise(SIGSTOP);
        pause();
        _exit(0);
    }
    else
    {
        stringstream stream;

        siginfo_t fake_info = {};
        fake_info.si_signo = SIGSEGV;
        fake_info.si_code = SEGV_ACCERR;
        fake_info.si_addr = (void *)0x12345678;

        write_exception_info(&fake_info, stream);
        ACUL_ASSERT(!stream.str().empty());

        // SIGSTOP awaiting
        int status = 0;
        ACUL_ASSERT(waitpid(child, &status, WUNTRACED) == child);
        ACUL_ASSERT(WIFSTOPPED(status));

        vector<char> buffer;
        bool ok = create_mini_dump(child, child, SIGSEGV, err.except_info.context, buffer);

        ACUL_ASSERT(ok && "create_mini_dump failed");
        ACUL_ASSERT(!buffer.empty() && "minidump buffer is empty");

        // Free child
        kill(child, SIGKILL);
        waitpid(child, nullptr, 0);
    }
#endif
}

void test_stacktrace()
{
    runtime_error err("Runtime error occurred");

    // Capture
#ifdef _WIN32
    RtlCaptureContext(&err.except_info.context);
#else
    ACUL_ASSERT(getcontext(&err.except_info.context) == 0);
#endif
    capture_stack_trace(err.except_info);
    ACUL_ASSERT(err.except_info.addresses_count > 0);

    // Write except info
    test_write_exception_info(err);
    {
        stringstream stream;
        write_frame_registers(stream, err.except_info.context);
        ACUL_ASSERT(!stream.str().empty());
    }
    {
        stringstream stream;
        write_stack_trace(stream, err.except_info);
        ACUL_ASSERT(!stream.str().empty());
    }
}

void test_exception()
{
    test_runtime_error();
    test_bad_alloc();
    test_bad_cast();
    test_out_of_range();
    test_stacktrace();
}