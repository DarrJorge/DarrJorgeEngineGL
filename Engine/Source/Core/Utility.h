#pragma once

namespace DarrJorge
{
class NonCopyable
{
protected:
    NonCopyable() = default;
    ~NonCopyable() = default;

    NonCopyable(const NonCopyable&) = delete;
    NonCopyable& operator=(const NonCopyable&) = delete;
};

// For objects that must keep a stable address (e.g. others hold raw pointers to them).
// Neither movable nor copyable: a copy would be a second object at another address just the same.
class NonMoveable
{
protected:
    NonMoveable() = default;
    ~NonMoveable() = default;

    NonMoveable(const NonMoveable&) = delete;
    NonMoveable& operator=(const NonMoveable&) = delete;

    NonMoveable(NonMoveable&&) = delete;
    NonMoveable& operator=(NonMoveable&&) = delete;
};
}  // namespace DarrJorge

#if defined(_MSC_VER)
#define PLATFORM_BREAK() __debugbreak()
#elif defined(__clang__) || defined(__GNUC__)
#define PLATFORM_BREAK() __builtin_trap()
#else
#include <signal.h>
#define PLATFORM_BREAK() raise(SIGTRAP)
#endif
