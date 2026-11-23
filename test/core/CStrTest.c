#include "mini/StrNoNamespace.h"
#include "mini/MemNoNamespace.h"
#include "mini/TypesNoNamespace.h"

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
    const bool matches = MemComp(copy, src, len + 1) == CompOrder__Equal;
    MemFree(copy);
    return matches;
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

    return 0;
}
