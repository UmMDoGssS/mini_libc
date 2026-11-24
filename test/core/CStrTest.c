#include "mini/StrNoNamespace.h"
#include "mini/MemNoNamespace.h"
#include "mini/TypesNoNamespace.h"
#include "platform/linux/x86_64/Syscall.h"

enum { PageSize = 4096, OutOfMemory = 12 };

static bool IsUnmapped(UPtr address) {
    const IPtr page = (IPtr) (address - address % PageSize);
    U8 residency;
    const I64 status = Syscall6(SyscallNumber__Mincore, page, PageSize, (IPtr) &residency, 0, 0, 0);
    return status == -OutOfMemory;
}

static bool CheckLengths(const char *src, USize len) {
    return Mini__CStrMethods.Len(src) == len && Mini__CStrMethods.TrueLen(src) == len + 1;
}

static bool CheckNew(const char *src, USize len) {
    const Mini__Res(CStr, MemAllocError) res = Mini__CStrMethods.New(src);
    const CStr *ptr = Mini__ResMethods(CStr, MemAllocError).GetOk(&res);
    if (ptr == nullptr || *ptr == nullptr || *ptr == src) {
        return false;
    }

    CStr copy = *ptr;
    const UPtr address = (UPtr) copy;
    const bool matches = MemComp(copy, src, len + 1) == CompOrder__Equal;
    Mini__CStrMethods.Drop(&copy);
    if (copy != nullptr || !IsUnmapped(address)) {
        return false;
    }

    Mini__CStrMethods.Drop(&copy);
    return matches && copy == nullptr;
}

static bool CheckNull(void) {
    if (Mini__CStrMethods.Len(nullptr) != 0 || Mini__CStrMethods.TrueLen(nullptr) != 0) {
        return false;
    }

    const Mini__Res(CStr, MemAllocError) res = Mini__CStrMethods.New(nullptr);
    const CStr *ptr = Mini__ResMethods(CStr, MemAllocError).GetOk(&res);
    if (ptr == nullptr || *ptr != nullptr) {
        return false;
    }

    CStr copy = *ptr;
    Mini__CStrMethods.Drop(&copy);
    return copy == nullptr;
}

int Main(void) {
    const char text[] = "mini_libc";
    const char with_nul[] = { 'a', 'b', '\0', 'c', '\0' };

    if (!CheckLengths("", 0) || !CheckLengths(text, sizeof(text) - 1) ||
        !CheckLengths(with_nul, 2)) {
        return 1;
    }

    if (!CheckNew("", 0)) {
        return 2;
    }

    if (!CheckNew(text, sizeof(text) - 1)) {
        return 3;
    }

    if (!CheckNew(with_nul, 2)) {
        return 4;
    }

    if (!CheckNull()) {
        return 5;
    }

    return 0;
}
