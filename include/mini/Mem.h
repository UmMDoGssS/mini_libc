/** @file
 * @brief Memory allocation and byte operations.
 *
 * Lengths count bytes. Byte operations with a zero length accept null pointers and access no
 * memory.
 */

#ifndef Mini__MemH_
#define Mini__MemH_

#include "Types.h"
#include "Error.h"

/** @brief Ordering of two byte ranges. */
typedef enum Mini__MemOrder {
    Mini__MemOrder__Less    = -1, /**< The left range comes before the right range. */
    Mini__MemOrder__Equal   = 0,  /**< The ranges contain identical bytes. */
    Mini__MemOrder__Greater = 1,  /**< The left range comes after the right range. */
} Mini__MemOrder;

/**
 * @brief Copies bytes between disjoint ranges.
 * @param[out] dst Writable range of at least @p len bytes.
 * @param[in] src Readable range of at least @p len bytes.
 * @param len Number of bytes to copy.
 */
void Mini__MemCopy(Mini__Any *restrict dst, const Mini__Any *restrict src, Mini__USize len);

/**
 * @brief Copies bytes between ranges that may overlap.
 * @param[out] dst Writable range of at least @p len bytes.
 * @param[in] src Readable range of at least @p len bytes.
 * @param len Number of bytes to move.
 */
void Mini__MemMove(Mini__Any *dst, const Mini__Any *src, Mini__USize len);

/**
 * @brief Fills a range with a repeated byte.
 * @param[out] dst Writable range of at least @p len bytes.
 * @param val Byte to write.
 * @param len Number of bytes to fill.
 */
void Mini__MemFill(Mini__Any *dst, Mini__Byte val, Mini__USize len);

/**
 * @brief Compares two ranges in unsigned byte order.
 * @param[in] left Readable range of at least @p len bytes.
 * @param[in] right Readable range of at least @p len bytes.
 * @param len Number of bytes in each range.
 * @return The ordering of the first differing bytes, or Mini__MemOrder__Equal if all bytes match
 *         or @p len is zero.
 */
[[nodiscard]]
Mini__MemOrder Mini__MemComp(const Mini__Any *left, const Mini__Any *right, Mini__USize len);

/** @brief Pointer to an allocation, or null for a successful zero-byte request. */
typedef Mini__Any *Mini__MemPtr;

/** @brief Reasons that a memory allocation can fail. */
typedef enum Mini__MemAllocError {
    Mini__MemAllocError__SizeOverflow, /**< The requested size calculation overflows. */
    Mini__MemAllocError__MapFailed,    /**< The OS could not map the requested memory. */
} Mini__MemAllocError;

Mini__DefineRes(Mini__MemPtr, Mini__MemAllocError);

/** @brief Allocation result holding a Mini__MemPtr or a Mini__MemAllocError. */
typedef Mini__Res(Mini__MemPtr, Mini__MemAllocError) Mini__MemAllocRes;

/**
 * @brief Allocates writable memory with 16-byte alignment.
 * @param len Number of bytes to allocate.
 * @return An owned pointer on success or a Mini__MemAllocError on failure. A zero-byte request
 *         succeeds with a null pointer and creates no allocation.
 *
 * The initial contents are unspecified. Release a non-null result with Mini__MemFree.
 */
[[nodiscard]]
Mini__MemAllocRes Mini__MemAlloc(Mini__USize len);

/**
 * @brief Allocates storage for an array and sets every byte to zero.
 * @param count Number of elements.
 * @param item_size Size of each element in bytes.
 * @return An owned, 16-byte-aligned pointer on success or a Mini__MemAllocError on failure.
 *         If either size argument is zero, succeeds with a null pointer.
 *
 * Returns Mini__MemAllocError__SizeOverflow if the size calculation overflows.
 * Release a non-null result with Mini__MemFree.
 */
[[nodiscard]]
Mini__MemAllocRes Mini__MemAllocZeroed(Mini__USize count, Mini__USize item_size);

/**
 * @brief Allocates an array and fills each slot with a byte copy of one initialized element.
 * @param count Number of elements.
 * @param item_size Size of each element in bytes.
 * @param[in] src Readable source element of @p item_size bytes, borrowed for the call.
 *                May be null if either size argument is zero.
 * @return An owned, 16-byte-aligned pointer on success or a Mini__MemAllocError on failure.
 *         If either size argument is zero, succeeds with a null pointer.
 *
 * Copies are shallow. Pointer members continue to refer to the same objects.
 * Returns Mini__MemAllocError__SizeOverflow if the size calculation overflows.
 * Release a non-null result with Mini__MemFree.
 */
[[nodiscard]]
Mini__MemAllocRes Mini__MemAllocFilled(
    Mini__USize count,
    Mini__USize item_size,
    const Mini__Any *src
);

/**
 * @brief Changes the size of an allocation and preserves its byte prefix.
 * @param ptr The original pointer to a live allocation, or null to allocate a new block.
 * @param len New size in bytes.
 * @return An owned, 16-byte-aligned pointer on nonzero success or a Mini__MemAllocError on
 *         failure. A zero-byte request releases @p ptr and succeeds with a null pointer.
 *
 * A null @p ptr behaves like Mini__MemAlloc. For a live allocation, the number of bytes
 * preserved is the smaller of the old and new lengths. Added bytes have unspecified contents.
 *
 * On success, use the returned pointer and discard previous pointers into the allocation.
 * The returned address may be unchanged. Release a non-null result with Mini__MemFree.
 * On failure, the original allocation remains valid and its contents are unchanged.
 */
[[nodiscard]]
Mini__MemAllocRes Mini__MemRealloc(Mini__Any *ptr, Mini__USize len);

/**
 * @brief Releases an allocation with a given length.
 * @param ptr The original pointer to a live allocation, or null to do nothing.
 * @param len The ammount of memory, in bytes, to be freed.
 *
 * The pointer and any pointers into the allocation become invalid after release.
 * If the OS fails to unmap the allocation, this function panics.
 */
void Mini__MemFreeWithLen(Mini__Any *ptr, Mini__USize len);

/**
 * @brief Releases an allocation from the memory API.
 * @param ptr The original pointer to a live allocation, or null to do nothing.
 *
 * The pointer and any pointers into the allocation become invalid after release.
 * If the OS fails to unmap the allocation, this function panics.
 */
void Mini__MemFree(Mini__Any *ptr);

#endif // Mini__MemH_
