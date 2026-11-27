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

static bool CheckOutOfRange(char *src, USize idx) {
    const Mini__Opt(char) opt = Mini__CStrMethods.At(src, idx);
    return Mini__OptMethods(char).IsNone(&opt) && Mini__CStrMethods.Get(src, idx) == nullptr;
}

static bool CheckIndexing(void) {
    char data[] = { 'a', 'b', '\0', 'c', '\0' };
    char empty[] = "";
    char *ptr = Mini__CStrMethods.Get(data, 1);
    if (ptr != &data[1]) {
        return false;
    }
    *ptr = 'z';

    const Mini__Opt(char) first = Mini__CStrMethods.At(data, 0);
    const Mini__Opt(char) last = Mini__CStrMethods.At(data, 1);
    const char *first_val = Mini__OptMethods(char).GetSome(&first);
    const char *last_val = Mini__OptMethods(char).GetSome(&last);
    if (first_val == nullptr || *first_val != 'a' || last_val == nullptr || *last_val != 'z') {
        return false;
    }

    return Mini__CStrMethods.Get(data, 0)
        == &data[0]
        && CheckOutOfRange(data, 2)
        && CheckOutOfRange(data, 3)
        && CheckOutOfRange(data, __SIZE_MAX__)
        && CheckOutOfRange(empty, 0)
        && CheckOutOfRange(nullptr, 0);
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

    if (!CheckIndexing()) {
        return 6;
    }

    return 0;
}
