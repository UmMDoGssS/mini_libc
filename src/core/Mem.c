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

#define IsMmapErr(x) ((UPtr)(x) >= (UPtr)-4095)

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
