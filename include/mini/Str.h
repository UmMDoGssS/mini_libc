/** @file
 * @brief Helpers for interfaces that use NUL-terminated strings.
 *
 * Call these methods through `Mini__CStrMethods`. Each method borrows a non-null pointer
 * to storage that is readable through the first NUL byte.
 *
 * - `Mini__CStrMethods.Len(self)` counts bytes before the first NUL.
 * - `Mini__CStrMethods.TrueLen(self)` counts bytes up to and including the first NUL.
 * - `Mini__CStrMethods.New(src)` returns a `Mini__Res(Mini__CStr, Mini__MemAllocError)`.
 *   On success, it holds an owned, writable copy through the first NUL. An empty string
 *   produces a one-byte copy. Release the copy with Mini__MemFree. On failure, the result
 *   holds the allocation error.
 */

#ifndef Mini__StringH
#define Mini__StringH

#include "mini/Types.h"
#include "mini/Macros.h"
#include "mini/Mem.h"
#include "mini/Error.h"

/** @brief Pointer to a writable NUL-terminated string. */
typedef char *Mini__CStr;
Mini__DefineRes(Mini__CStr, Mini__MemAllocError);

Mini__DefineMethods(
    Mini__CStrMethods,
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__USize, Len, (const char *self), {
            Mini__USize len = 0;

            while (self[len] != '\0') {
                ++len;
            }

            return len;
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__USize, TrueLen, (const char *self), {
            return Mini__MangleName_(Mini__CStrMethods, Len)(self) + 1;
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Res(Mini__CStr, Mini__MemAllocError), New, (const char *src), {
            Mini__USize len = Mini__MangleName_(Mini__CStrMethods, TrueLen)(src);
            Mini__MemAllocRes alloc_res = Mini__MemAllocFilled(1, len, src);

            if (Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).IsErr(&alloc_res)) {
                return Mini__ResMethods(Mini__CStr, Mini__MemAllocError).MakeErr(
                    *Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).GetErr(&alloc_res)
                );
            }

            return Mini__ResMethods(Mini__CStr, Mini__MemAllocError).MakeOk(
                (char *) *Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).GetOk(&alloc_res)
            );
        }
    )
);

#endif // Mini__StringH
