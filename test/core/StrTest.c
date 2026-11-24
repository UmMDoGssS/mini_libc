#include "mini/Str.h"
#include "platform/linux/x86_64/Syscall.h"

typedef Mini__Res(Mini__Str, Mini__MemAllocError) StrRes;

enum { InlineCap = 16, PageSize = 4096, OutOfMemory = 12 };

static bool IsEmpty(const Mini__Str *str) {
    return Mini__StrMethods.IsShort(str) && !Mini__StrMethods.IsLong(str) && str->cap_ == 0;
}

static bool IsUnmapped(Mini__UPtr address) {
    const Mini__IPtr page = (Mini__IPtr) (address - address % PageSize);
    Mini__U8 residency;
    const Mini__I64 status
        = Syscall6(SyscallNumber__Mincore, page, PageSize, (Mini__IPtr) &residency, 0, 0, 0);
    return status == -OutOfMemory;
}

static bool CheckOwnedCopy(StrRes res, const char *src, Mini__USize len) {
    const Mini__Str *value = Mini__ResMethods(Mini__Str, Mini__MemAllocError).GetOk(&res);
    if (value == nullptr) {
        return false;
    }

    Mini__Str str = *value;
    const bool is_short = len <= InlineCap;
    if (Mini__StrMethods.IsShort(&str) != is_short || Mini__StrMethods.IsLong(&str) == is_short) {
        return false;
    }

    const char *data = is_short ? str.short_str_ : str.long_str_.data_;
    const Mini__USize actual_len = is_short ? str.cap_ : str.long_str_.len_;
    if (data == nullptr || data == src || actual_len != len) {
        return false;
    }

    const Mini__UPtr address = (Mini__UPtr) data;
    const bool matches = Mini__MemComp(data, src, len) == Mini__CompOrder__Equal;

    Mini__StrMethods.Drop(&str);
    if (!matches || !IsEmpty(&str) || (!is_short && !IsUnmapped(address))) {
        return false;
    }

    Mini__StrMethods.Drop(&str);
    return IsEmpty(&str);
}

static bool CheckNewFromCStr(void) {
    char data[] = "abcdefghijklmnopq";
    const Mini__USize lengths[] = { InlineCap + 1, InlineCap, InlineCap - 1, 0 };

    for (Mini__USize i = 0; i < sizeof(lengths) / sizeof(lengths[0]); ++i) {
        const Mini__USize len = lengths[i];
        data[len] = '\0';
        if (!CheckOwnedCopy(Mini__StrMethods.NewFromCStr(data), data, len)) {
            return false;
        }
    }

    return true;
}

static bool CheckNewFromView(void) {
    const char data[InlineCap + 1] = { 'a', '\0', 'b', [InlineCap - 1] = 'y', [InlineCap] = 'z' };
    const Mini__USize lengths[] = { 1, 2, InlineCap - 1, InlineCap, InlineCap + 1 };

    for (Mini__USize i = 0; i < sizeof(lengths) / sizeof(lengths[0]); ++i) {
        const Mini__USize len = lengths[i];
        const Mini__StrView view = Mini__StrViewMethods.Make(data, len);
        if (!CheckOwnedCopy(Mini__StrMethods.NewFromView(&view), data, len)) {
            return false;
        }
    }

    const Mini__StrView empty = {};
    return CheckOwnedCopy(Mini__StrMethods.NewFromView(&empty), nullptr, 0);
}

int Main(void) {
    const Mini__Str empty = Mini__StrMethods.MakeEmpty();
    if (!IsEmpty(&empty)) {
        return 1;
    }
    if (!CheckNewFromCStr()) {
        return 2;
    }
    if (!CheckNewFromView()) {
        return 3;
    }

    return 0;
}
