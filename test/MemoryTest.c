#include "mini/ErrorNoNamespace.h"
#include "mini/MemNoNamespace.h"
#include "mini/TypesNoNamespace.h"
#include "platform/linux/x86_64/Syscall.h"

Any *memset(Any *dst, int val, USize len);
Any *memmove(Any *dst, const Any *src, USize len);
int memcmp(const Any *left, const Any *right, USize len);

static bool CheckMemset(void) {
    Byte bytes[] = { 1, 2, 3, 4, 5 };

    return memset(bytes + 1, 0x1a5, 3) == bytes + 1 && memset(bytes + 1, 0, 0) == bytes + 1 &&
        bytes[0] == 1 && bytes[1] == 0xa5 && bytes[2] == 0xa5 && bytes[3] == 0xa5 && bytes[4] == 5;
}

static bool CheckMemmove(void) {
    Byte bytes[] = { 1, 2, 3, 4, 5 };

    if (memmove(bytes + 1, bytes, 4) != bytes + 1 || bytes[0] != 1 || bytes[1] != 1 ||
        bytes[2] != 2 || bytes[3] != 3 || bytes[4] != 4) {
        return false;
    }

    return memmove(bytes, bytes + 1, 4) == bytes && memmove(bytes, bytes, sizeof(bytes)) == bytes &&
        memmove(bytes, bytes + 1, 0) == bytes && bytes[0] == 1 && bytes[1] == 2 && bytes[2] == 3 &&
        bytes[3] == 4 && bytes[4] == 4;
}

static bool CheckMemcmp(void) {
    const Byte left[] = { 3, 0x80, 0 };
    const Byte right[] = { 3, 0x7f, 255 };

    return memcmp(left, right, 0) == 0 && memcmp(left, right, 1) == 0 &&
        memcmp(left, left, sizeof(left)) == 0 && memcmp(left, right, sizeof(left)) > 0 &&
        memcmp(right, left, sizeof(right)) < 0;
}

static bool CheckMemCopy(void) {
    const Byte src[] = { 0, 0x80, 0xff, 0 };
    Byte dst[] = { 1, 2, 3, 4 };

    MemCopy(dst + 1, src + 1, 2);

    return dst[0] == 1 && dst[1] == 0x80 && dst[2] == 0xff && dst[3] == 4;
}

static bool CheckMemMove(void) {
    Byte bytes[] = { 0xaa, 1, 2, 3, 4, 0xbb };
    const Byte after_right[] = { 0xaa, 1, 1, 2, 3, 0xbb };
    const Byte after_left[] = { 0xaa, 1, 2, 3, 3, 0xbb };

    MemMove(bytes + 2, bytes + 1, 3);
    if (memcmp(bytes, after_right, sizeof(bytes)) != 0) {
        return false;
    }

    MemMove(bytes + 1, bytes + 2, 3);
    if (memcmp(bytes, after_left, sizeof(bytes)) != 0) {
        return false;
    }

    MemMove(bytes, bytes, sizeof(bytes));
    return memcmp(bytes, after_left, sizeof(bytes)) == 0;
}

static bool CheckMemFill(void) {
    Byte bytes[] = { 1, 2, 3, 4, 5 };

    MemFill(bytes + 1, 0xa5, 3);
    if (bytes[0] != 1 || bytes[1] != 0xa5 || bytes[2] != 0xa5 || bytes[3] != 0xa5 ||
        bytes[4] != 5) {
        return false;
    }

    MemFill(bytes + 2, 0, 1);
    return bytes[0] == 1 && bytes[1] == 0xa5 && bytes[2] == 0 && bytes[3] == 0xa5 && bytes[4] == 5;
}

static bool CheckMemComp(void) {
    const Byte left[] = { 3, 0x80, 0 };
    const Byte right[] = { 3, 0x7f, 255 };
    const Byte equal[] = { 3, 0x80, 0 };

    const MemOrder order = MemComp(left, right, sizeof(left));
    return order == MemOrder__Greater && MemComp(right, left, sizeof(left)) == MemOrder__Less &&
        MemComp(left, equal, sizeof(left)) == MemOrder__Equal &&
        MemComp(left, right, 1) == MemOrder__Equal;
}

static bool CheckEmptyRange(void) {
    Byte byte = 42;

    MemCopy(nullptr, nullptr, 0);
    MemMove(nullptr, nullptr, 0);
    MemFill(nullptr, 0xff, 0);
    MemCopy(&byte, nullptr, 0);
    MemMove(&byte, nullptr, 0);
    MemFill(&byte, 0xff, 0);

    return byte == 42 && MemComp(nullptr, nullptr, 0) == MemOrder__Equal;
}

static bool IsEmptyAlloc(MemAllocRes res) {
    const MemPtr *ptr = ResMethods(MemPtr, MemAllocError).GetOk(&res);
    return ptr != nullptr && *ptr == nullptr;
}

static bool CheckZeroSizeAlloc(void) {
    const MemAllocRes res = MemAlloc(0);
    MemFree(nullptr);
    return IsEmptyAlloc(res);
}

static bool HasAllocError(MemAllocRes res, MemAllocError expected) {
    const MemAllocError *err = ResMethods(MemPtr, MemAllocError).GetErr(&res);
    return err != nullptr && *err == expected;
}

static bool CheckMemAllocErrors(void) {
    return HasAllocError(MemAlloc(__SIZE_MAX__), MemAllocError__SizeOverflow) &&
        HasAllocError(MemAlloc((USize) 1 << 60), MemAllocError__MapFailed);
}

static bool CheckEmptyArrayAlloc(void) {
    return IsEmptyAlloc(MemAllocZeroed(0, 2)) && IsEmptyAlloc(MemAllocZeroed(3, 0)) &&
        IsEmptyAlloc(MemAllocFilled(0, 2, nullptr)) && IsEmptyAlloc(MemAllocFilled(3, 0, nullptr));
}

static bool CheckArrayAllocError(USize count, USize item_size, MemAllocError expected) {
    const Byte src[] = { 0x12, 0x34 };
    return HasAllocError(MemAllocZeroed(count, item_size), expected) &&
        HasAllocError(MemAllocFilled(count, item_size, src), expected);
}

enum { PageSize = 4096, AllocAlignment = 16, OutOfMemory = 12 };

static bool IsUnmapped(UPtr address) {
    const IPtr page = (IPtr) (address - address % PageSize);
    U8 residency;
    return Syscall6(SyscallNumber__Mincore, page, PageSize, (IPtr) &residency, 0, 0, 0) ==
        -OutOfMemory;
}

static bool CheckMemAlloc(void) {
    const USize len = PageSize + 1;
    const MemAllocRes small = MemAlloc(1);
    const MemAllocRes large = MemAlloc(len);
    const MemPtr *small_ptr = ResMethods(MemPtr, MemAllocError).GetOk(&small);
    const MemPtr *large_ptr = ResMethods(MemPtr, MemAllocError).GetOk(&large);
    if (small_ptr == nullptr || *small_ptr == nullptr || large_ptr == nullptr ||
        *large_ptr == nullptr) {
        return false;
    }

    const UPtr small_address = (UPtr) *small_ptr;
    const UPtr large_address = (UPtr) *large_ptr;
    if (small_address % AllocAlignment != 0 || large_address % AllocAlignment != 0) {
        return false;
    }

    volatile Byte *small_bytes = *small_ptr;
    volatile Byte *large_bytes = *large_ptr;
    small_bytes[0] = 17;
    large_bytes[0] = 39;
    large_bytes[len - 1] = 73;
    if (large_bytes[0] != 39 || large_bytes[len - 1] != 73) {
        return false;
    }

    MemFree(*large_ptr);
    if (!IsUnmapped(large_address) || !IsUnmapped(large_address + len - 1) ||
        small_bytes[0] != 17) {
        return false;
    }

    MemFree(*small_ptr);
    return IsUnmapped(small_address);
}

static bool CheckMemAllocZeroed(void) {
    const USize count = PageSize + 1;
    const USize item_size = 2;
    const MemAllocRes res = MemAllocZeroed(count, item_size);
    const MemPtr *ptr = ResMethods(MemPtr, MemAllocError).GetOk(&res);
    if (ptr == nullptr || *ptr == nullptr || (UPtr) *ptr % AllocAlignment != 0) {
        return false;
    }

    const Byte *bytes = *ptr;
    const USize len = count * item_size;
    for (USize index = 0; index < len; ++index) {
        if (bytes[index] != 0) {
            return false;
        }
    }

    MemFree(*ptr);
    return true;
}

static bool CheckMemAllocFilled(void) {
    typedef struct FillItem {
        I32 fd;
        U32 flags;
    } FillItem;

    const USize count = 3;
    FillItem src = { .fd = -1, .flags = 0xa5 };
    const MemAllocRes res = MemAllocFilled(count, sizeof(src), &src);
    const MemPtr *ptr = ResMethods(MemPtr, MemAllocError).GetOk(&res);
    if (ptr == nullptr || *ptr == nullptr || (UPtr) *ptr % AllocAlignment != 0) {
        return false;
    }

    volatile FillItem *items = *ptr;
    for (USize index = 0; index < count; ++index) {
        if (items[index].fd != src.fd || items[index].flags != src.flags) {
            return false;
        }
    }

    items[1] = (FillItem){ .fd = 7, .flags = 0x5a };
    const bool independent = src.fd == -1 && src.flags == 0xa5 && items[0].fd == -1 &&
        items[0].flags == 0xa5 && items[2].fd == -1 && items[2].flags == 0xa5;
    MemFree(*ptr);
    return independent;
}

int Main(void) {
    if (!CheckMemset()) {
        return 1;
    }
    if (!CheckMemmove()) {
        return 2;
    }
    if (!CheckMemcmp()) {
        return 3;
    }
    if (!CheckMemCopy()) {
        return 4;
    }
    if (!CheckMemMove()) {
        return 5;
    }
    if (!CheckMemFill()) {
        return 6;
    }
    if (!CheckMemComp()) {
        return 7;
    }
    if (!CheckEmptyRange()) {
        return 8;
    }
    if (!CheckZeroSizeAlloc()) {
        return 9;
    }
    if (!CheckMemAllocErrors()) {
        return 10;
    }
    if (!CheckMemAlloc()) {
        return 11;
    }
    if (!CheckEmptyArrayAlloc()) {
        return 12;
    }
    if (!CheckArrayAllocError(__SIZE_MAX__ / 2 + 1, 2, MemAllocError__SizeOverflow)) {
        return 13;
    }
    if (!CheckArrayAllocError(__SIZE_MAX__, 1, MemAllocError__SizeOverflow)) {
        return 14;
    }
    // This length fits in USize but exceeds the Linux x86-64 userspace address space.
    if (!CheckArrayAllocError((USize) 1 << 59, 2, MemAllocError__MapFailed)) {
        return 15;
    }
    if (!CheckMemAllocZeroed()) {
        return 16;
    }
    if (!CheckMemAllocFilled()) {
        return 17;
    }

    return 0;
}
