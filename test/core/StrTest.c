#include "mini/Str.h"
#include "platform/linux/x86_64/Syscall.h"

typedef Mini__Res(Mini__Str, Mini__MemAllocError) StrRes;

enum { InlineCap = 16, PageSize = 4096, OutOfMemory = 12, AddressSpaceLimit = 9 };

static const char PreviousData[] = "previous destination";

static bool IsEmpty(const Mini__Str *str) {
    return Mini__StrMethods.IsShort(str) && !Mini__StrMethods.IsLong(str) && str->len_ == 0;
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
    const bool enough_cap = is_short || str.long_str_.cap_ >= len;
    if (data == nullptr || data == src || str.len_ != len || !enough_cap) {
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

static bool CheckOutOfRange(Mini__Str *str, Mini__USize idx) {
    const Mini__Opt(char) opt = Mini__StrMethods.At(str, idx);
    return Mini__OptMethods(char).IsNone(&opt) && Mini__StrMethods.Get(str, idx) == nullptr;
}

static bool CheckIndices(Mini__Str *str, const char *src, Mini__USize len) {
    char *data = Mini__StrMethods.IsShort(str) ? str->short_str_ : str->long_str_.data_;

    for (Mini__USize idx = 0; idx < len; ++idx) {
        const Mini__Opt(char) opt = Mini__StrMethods.At(str, idx);
        const char *val = Mini__OptMethods(char).GetSome(&opt);
        if (val == nullptr || *val != src[idx] || Mini__StrMethods.Get(str, idx) != &data[idx]) {
            return false;
        }
    }

    char *last = Mini__StrMethods.Get(str, len - 1);
    if (last == nullptr) {
        return false;
    }

    *last = 'z';
    const Mini__Opt(char) opt = Mini__StrMethods.At(str, len - 1);
    const char *val = Mini__OptMethods(char).GetSome(&opt);
    if (val == nullptr || *val != 'z') {
        return false;
    }

    return CheckOutOfRange(str, len) && CheckOutOfRange(str, __SIZE_MAX__);
}

static bool CheckOwnedIndexing(const char *src, Mini__USize len) {
    const Mini__StrView view = Mini__StrViewMethods.Make(src, len);
    const StrRes res = Mini__StrMethods.NewFromView(&view);
    const Mini__Str *val = Mini__ResMethods(Mini__Str, Mini__MemAllocError).GetOk(&res);
    if (val == nullptr) {
        return false;
    }

    Mini__Str str = *val;
    bool valid = CheckIndices(&str, src, len);
    if (valid && len > InlineCap + 1) {
        // Keep the heap allocation and leave a byte past the new logical end.
        --str.len_;
        valid = str.long_str_.cap_ >= len && CheckOutOfRange(&str, str.len_);
    }

    Mini__StrMethods.Drop(&str);
    return valid;
}

static bool CheckCopyAndAcquire(const char *data, Mini__USize src_len, Mini__USize len) {
    const Mini__StrView view = Mini__StrViewMethods.Make(data, src_len);
    const StrRes res = Mini__StrMethods.NewFromView(&view);
    const Mini__Str *value = Mini__ResMethods(Mini__Str, Mini__MemAllocError).GetOk(&res);
    if (value == nullptr) {
        return false;
    }

    Mini__Str src = *value;
    // Let the heap fixture retain a byte of spare capacity.
    src.len_ = len;
    const bool is_long = Mini__StrMethods.IsLong(&src);
    const char *original = is_long ? src.long_str_.data_ : src.short_str_;
    const Mini__UPtr address = (Mini__UPtr) original;
    const Mini__USize cap = is_long ? src.long_str_.cap_ : 0;
    if (!CheckOwnedCopy(Mini__StrMethods.NewCopy(&src), original, len) || src.len_ != len) {
        return false;
    }

    if (Mini__MemComp(original, data, len) != Mini__CompOrder__Equal) {
        return false;
    }

    Mini__Str acquired = Mini__StrMethods.NewAcquire(&src);
    if (!IsEmpty(&src) || acquired.len_ != len || Mini__StrMethods.IsLong(&acquired) != is_long) {
        return false;
    }

    const char *acquired_data = is_long ? acquired.long_str_.data_ : acquired.short_str_;
    if (is_long && ((Mini__UPtr) acquired_data != address || acquired.long_str_.cap_ != cap)) {
        return false;
    }

    Mini__StrMethods.Drop(&src);
    const bool matches = Mini__MemComp(acquired_data, data, len) == Mini__CompOrder__Equal;
    Mini__StrMethods.Drop(&acquired);
    return matches && IsEmpty(&acquired) && (!is_long || IsUnmapped(address));
}

static bool CheckCopyAndAcquireCases(void) {
    const char data[InlineCap + 2] = { 'a', '\0', 'b', [InlineCap - 1] = 'x', [InlineCap] = 'y' };

    return CheckCopyAndAcquire(data, 0, 0)
        && CheckCopyAndAcquire(data, InlineCap, InlineCap)
        && CheckCopyAndAcquire(data, InlineCap + 1, InlineCap + 1)
        && CheckCopyAndAcquire(data, sizeof(data), InlineCap + 1);
}

static Mini__Str MakeStr(const char *data, Mini__USize len) {
    const Mini__StrView view = Mini__StrViewMethods.Make(data, len);
    const StrRes res = Mini__StrMethods.NewFromView(&view);
    return Mini__ResMethods(Mini__Str, Mini__MemAllocError).Unwrap(&res);
}

static bool HasBytes(Mini__Str *str, const char *data, Mini__USize len) {
    const char *ptr = Mini__StrMethods.Get(str, 0);
    return str->len_ == len && Mini__MemComp(ptr, data, len) == Mini__CompOrder__Equal;
}

static bool CheckCopyAssignment(const char *data, Mini__USize len) {
    Mini__Str src = MakeStr(data, len);
    Mini__Str dst = MakeStr(PreviousData, sizeof(PreviousData) - 1);
    const Mini__UPtr old_address = (Mini__UPtr) Mini__StrMethods.Get(&dst, 0);
    const Mini__Opt(Mini__MemAllocError) opt = Mini__StrMethods.Copy(&dst, &src);
    char *dst_ptr = Mini__StrMethods.Get(&dst, 0);

    if (!Mini__OptMethods(Mini__MemAllocError).IsNone(&opt)
        || ((Mini__UPtr) dst_ptr != old_address && !IsUnmapped(old_address))
        || (len != 0 && dst_ptr == Mini__StrMethods.Get(&src, 0))
        || !HasBytes(&dst, data, len)) {
        return false;
    }

    if (len != 0) {
        *dst_ptr = 'z';
    }
    Mini__StrMethods.Drop(&dst);
    const bool valid = HasBytes(&src, data, len);
    Mini__StrMethods.Drop(&src);
    return valid;
}

static bool CheckAcquireAssignment(const char *data, Mini__USize src_len, Mini__USize len) {
    Mini__Str src = MakeStr(data, src_len);
    Mini__Str dst = MakeStr(PreviousData, sizeof(PreviousData) - 1);
    // Keep spare capacity in the heap fixture to check that it transfers too.
    src.len_ = len;
    const bool is_long = Mini__StrMethods.IsLong(&src);
    const Mini__USize cap = is_long ? src.long_str_.cap_ : 0;
    const Mini__UPtr src_address = (Mini__UPtr) Mini__StrMethods.Get(&src, 0);
    const Mini__UPtr old_address = (Mini__UPtr) Mini__StrMethods.Get(&dst, 0);

    Mini__StrMethods.Acquire(&dst, &src);
    if (!IsEmpty(&src) || !IsUnmapped(old_address) || dst.len_ != len) {
        return false;
    }
    const Mini__UPtr dst_address = (Mini__UPtr) Mini__StrMethods.Get(&dst, 0);
    if (is_long && (dst_address != src_address || dst.long_str_.cap_ != cap)) {
        return false;
    }

    Mini__StrMethods.Drop(&src);
    const bool valid = HasBytes(&dst, data, len);
    Mini__StrMethods.Drop(&dst);
    return valid && (!is_long || IsUnmapped(src_address));
}

static bool CheckSelfAssignment(const char *data, Mini__USize len) {
    Mini__Str str = MakeStr(data, len);
    const Mini__Opt(Mini__MemAllocError) opt = Mini__StrMethods.Copy(&str, &str);
    const Mini__UPtr address = (Mini__UPtr) Mini__StrMethods.Get(&str, 0);
    const bool is_long = len > InlineCap;

    if (!Mini__OptMethods(Mini__MemAllocError).IsNone(&opt)
        || (is_long && IsUnmapped(address))
        || !HasBytes(&str, data, len)) {
        return false;
    }

    Mini__StrMethods.Acquire(&str, &str);
    const Mini__UPtr acquired_address = (Mini__UPtr) Mini__StrMethods.Get(&str, 0);
    if (acquired_address
        != address
        || (is_long && IsUnmapped(address))
        || !HasBytes(&str, data, len)) {
        return false;
    }

    Mini__StrMethods.Drop(&str);
    return true;
}

static bool GetOrSetAddressSpaceLimit(const Mini__U64 *limit, Mini__U64 *old_limit) {
    const Mini__I64 status = Syscall6(
        SyscallNumber__Prlimit64,
        0,
        AddressSpaceLimit,
        (Mini__IPtr) limit,
        (Mini__IPtr) old_limit,
        0,
        0
    );
    return status == 0;
}

static bool CheckCopyAllocationFailure(void) {
    static const char data[PageSize + 1] = { 'a', '\0', 'b', [PageSize] = 'z' };
    Mini__Str src = MakeStr(data, sizeof(data));
    Mini__Str dst = MakeStr(PreviousData, sizeof(PreviousData) - 1);
    const Mini__UPtr address = (Mini__UPtr) Mini__StrMethods.Get(&dst, 0);
    Mini__U64 old_limit[2];
    if (!GetOrSetAddressSpaceLimit(nullptr, old_limit)) {
        return false;
    }

    // Lower the soft limit so the next allocation fails while existing mappings stay valid.
    const Mini__U64 limit[2] = { 0, old_limit[1] };
    if (!GetOrSetAddressSpaceLimit(limit, nullptr)) {
        return false;
    }
    const Mini__Opt(Mini__MemAllocError) opt = Mini__StrMethods.Copy(&dst, &src);
    if (!GetOrSetAddressSpaceLimit(old_limit, nullptr)) {
        return false;
    }

    const Mini__MemAllocError *err = Mini__OptMethods(Mini__MemAllocError).GetSome(&opt);
    const Mini__UPtr dst_address = (Mini__UPtr) Mini__StrMethods.Get(&dst, 0);
    if (err
        == nullptr
        || *err
        != Mini__MemAllocError__MapFailed
        || dst_address
        != address
        || IsUnmapped(address)) {
        return false;
    }

    const bool valid = HasBytes(&dst, PreviousData, sizeof(PreviousData) - 1)
        && HasBytes(&src, data, sizeof(data));
    Mini__StrMethods.Drop(&dst);
    Mini__StrMethods.Drop(&src);
    return valid;
}

int Main(void) {
    const char short_data[] = { 'a', '\0', 'b' };
    const char long_data[InlineCap + 2] = { 'a', '\0', 'b', [InlineCap + 1] = 'q' };
    Mini__Str empty = Mini__StrMethods.MakeEmpty();

    if (!IsEmpty(&empty)) {
        return 1;
    }
    if (!CheckNewFromCStr()) {
        return 2;
    }
    if (!CheckNewFromView()) {
        return 3;
    }
    if (!CheckOwnedIndexing(short_data, sizeof(short_data))) {
        return 4;
    }
    if (!CheckOwnedIndexing(long_data, sizeof(long_data))) {
        return 5;
    }
    if (!CheckOutOfRange(&empty, 0)) {
        return 6;
    }
    if (!CheckCopyAndAcquireCases()) {
        return 7;
    }
    if (!CheckCopyAssignment(short_data, 0)
        || !CheckCopyAssignment(short_data, sizeof(short_data))
        || !CheckCopyAssignment(long_data, sizeof(long_data))) {
        return 8;
    }
    if (!CheckAcquireAssignment(short_data, 0, 0)
        || !CheckAcquireAssignment(short_data, sizeof(short_data), sizeof(short_data))
        || !CheckAcquireAssignment(long_data, sizeof(long_data), InlineCap + 1)) {
        return 9;
    }
    if (!CheckSelfAssignment(short_data, sizeof(short_data))
        || !CheckSelfAssignment(long_data, sizeof(long_data))) {
        return 10;
    }
    if (!CheckCopyAllocationFailure()) {
        return 11;
    }

    return 0;
}
