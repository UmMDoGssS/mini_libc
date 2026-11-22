#include "mini/ErrorNoNamespace.h"
#include "mini/MemNoNamespace.h"
#include "mini/TypesNoNamespace.h"
#include "mini/SysNoNamespace.h"

// Memory entry points for the freestanding Clang runtime.

Any *memcpy(Any *restrict dst, const Any *restrict src, USize len) {
    Byte *dst_bytes = dst;
    const Byte *src_bytes = src;

    for (USize index = 0; index < len; ++index) {
        dst_bytes[index] = src_bytes[index];
    }

    return dst;
}

Any *memset(Any *dst, int val, USize len) {
    Byte *dst_bytes = dst;
    const Byte fill = (Byte) val;

    for (USize index = 0; index < len; ++index) {
        dst_bytes[index] = fill;
    }

    return dst;
}

Any *memmove(Any *dst, const Any *src, USize len) {
    Byte *dst_bytes = dst;
    const Byte *src_bytes = src;

    // Order addresses as integers, including when the buffers are in separate objects.
    const UPtr dst_address = (UPtr) dst;
    const UPtr src_address = (UPtr) src;

    if (dst_address < src_address) {
        for (USize index = 0; index < len; ++index) {
            dst_bytes[index] = src_bytes[index];
        }
    } else if (dst_address > src_address) {
        for (USize index = len; index != 0; --index) {
            dst_bytes[index - 1] = src_bytes[index - 1];
        }
    }

    return dst;
}

int memcmp(const Any *left, const Any *right, USize len) {
    const Byte *left_bytes = left;
    const Byte *right_bytes = right;

    for (USize index = 0; index < len; ++index) {
        if (left_bytes[index] != right_bytes[index]) {
            return left_bytes[index] - right_bytes[index];
        }
    }

    return 0;
}

void MemCopy(Any *restrict dst, const Any *restrict src, USize len) {
    if (len != 0) {
        memcpy(dst, src, len);
    }
}

void MemMove(Any *dst, const Any *src, USize len) {
    if (len != 0) {
        memmove(dst, src, len);
    }
}

void MemFill(Any *dst, Byte val, USize len) {
    if (len != 0) {
        memset(dst, val, len);
    }
}

MemOrder MemComp(const Any *left, const Any *right, USize len) {
    if (len == 0) {
        return MemOrder__Equal;
    }

    const int order = memcmp(left, right, len);
    if (order < 0) {
        return MemOrder__Less;
    }
    return order == 0 ? MemOrder__Equal : MemOrder__Greater;
}

typedef struct AllocatedMemHeader {
    alignas(__BIGGEST_ALIGNMENT__) USize mapped_len;
} AllocatedMemHeader;

MemAllocRes MemAlloc(USize len) {
    if (len == 0) {
        return ResMethods(MemPtr, MemAllocError).MakeOk(nullptr);
    }

    if (len > __SIZE_MAX__ - sizeof(AllocatedMemHeader)) {
        return ResMethods(MemPtr, MemAllocError).MakeErr(MemAllocError__SizeOverflow);
    }

    USize mapped_len = len + sizeof(AllocatedMemHeader);

    IPtr mapped_address = SysMmap(
        nullptr,
        mapped_len,
        MmapProt__Read | MmapProt__Write,
        MmapFlag__Private | MmapFlag__Anonymous,
        -1,
        0
    );

    if (-4095 <= mapped_address && mapped_address < 0) {
        return ResMethods(MemPtr, MemAllocError).MakeErr(MemAllocError__MapFailed);
    }

    AllocatedMemHeader *header = (Any *) mapped_address;
    header->mapped_len = mapped_len;

    return ResMethods(MemPtr, MemAllocError).MakeOk(header + 1);
}

MemAllocRes MemAllocZeroed(USize count, USize item_size) {
    if (count == 0 || item_size == 0) {
        return ResMethods(MemPtr, MemAllocError).MakeOk(nullptr);
    }

    if (count > __SIZE_MAX__ / item_size) {
        return ResMethods(MemPtr, MemAllocError).MakeErr(MemAllocError__SizeOverflow);
    }

    MemAllocRes alloc_res = MemAlloc(count * item_size);

    if (ResMethods(MemPtr, MemAllocError).IsOk(&alloc_res)) {
        Any *ptr = ResMethods(MemPtr, MemAllocError).Unwrap(&alloc_res);
        MemFill(ptr, 0, count * item_size);
        return ResMethods(MemPtr, MemAllocError).MakeOk(ptr);
    }

    return alloc_res;
}

MemAllocRes MemAllocFilled(USize count, USize item_size, const Any *src) {
    if (count == 0 || item_size == 0) {
        return ResMethods(MemPtr, MemAllocError).MakeOk(nullptr);
    }

    if (count > __SIZE_MAX__ / item_size) {
        return ResMethods(MemPtr, MemAllocError).MakeErr(MemAllocError__SizeOverflow);
    }

    MemAllocRes alloc_res = MemAlloc(count * item_size);

    if (ResMethods(MemPtr, MemAllocError).IsOk(&alloc_res)) {
        // Cast to Byte * so that we can perform pointer arithmetic
        Byte *ptr = ResMethods(MemPtr, MemAllocError).Unwrap(&alloc_res);

        for (USize i = 0; i < count; ++i) {
            MemCopy(ptr + i * item_size, src, item_size);
        }

        return ResMethods(MemPtr, MemAllocError).MakeOk(ptr);
    }

    return alloc_res;
}

MemAllocRes MemRealloc(Any *ptr, USize len) {
    if (len == 0) {
        MemFree(ptr);
        return ResMethods(MemPtr, MemAllocError).MakeOk(nullptr);
    }

    if (!ptr) {
        return MemAlloc(len);
    }

    AllocatedMemHeader *header = (AllocatedMemHeader *) ptr - 1;
    USize old_len = header->mapped_len - sizeof(AllocatedMemHeader);

    if (len == old_len) {
        return ResMethods(MemPtr, MemAllocError).MakeOk(ptr);
    }

    if (len < old_len) {
        // The starting index of Munmap must be page aligned
        const USize PageSize = 4096;
        const USize new_mapped_len = sizeof(AllocatedMemHeader) + len;
        const USize kept_len = (new_mapped_len + PageSize - 1) / PageSize * PageSize;

        if (kept_len < header->mapped_len) {
            MemFreeWithLen((Byte *) header + kept_len, header->mapped_len - kept_len);
        }

        header->mapped_len = new_mapped_len;
        return ResMethods(MemPtr, MemAllocError).MakeOk(ptr);
    }

    MemAllocRes alloc_res = MemAlloc(len);

    if (ResMethods(MemPtr, MemAllocError).IsErr(&alloc_res)) {
        return alloc_res;
    }

    Byte *new_ptr = ResMethods(MemPtr, MemAllocError).Unwrap(&alloc_res);
    MemCopy(new_ptr, ptr, old_len);
    MemFree(ptr);

    return ResMethods(MemPtr, MemAllocError).MakeOk(new_ptr);
}

void MemFreeWithLen(Any *ptr, USize len) {
    if (len == 0) {
        return;
    }

    I32 status = SysMunmap(ptr, len);

    if (status != 0) {
        Panic();
    }
}

void MemFree(Any *ptr) {
    if (!ptr) {
        return;
    }

    AllocatedMemHeader *header = (AllocatedMemHeader *) ptr - 1;
    USize mapped_len = header->mapped_len;
    I32 status = SysMunmap(header, mapped_len);

    if (status != 0) {
        Panic();
    }
}
