/** @file
 * @brief Helpers for NUL-terminated strings and borrowed byte ranges.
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

/**
 * @brief Borrowed view of a byte range with an explicit length.
 *
 * Keep the backing bytes readable for every use of the view and any subviews. Copying a
 * view copies its pointer and length. The range may contain NUL bytes. A zero-initialized
 * view is empty.
 */
typedef struct Mini__StrView {
    const char *data_;
    Mini__USize len_;
} Mini__StrView;

Mini__DefineOpt(Mini__USize);
Mini__DefineOpt(Mini__StrView);

/**
 * @brief Methods for Mini__StrView.
 *
 * Pass pointers to initialized views as `self`, `other`, `needle`, `prefix`, and `suffix`.
 * Lengths and positions are measured in bytes, and positions are zero-based.
 *
 * - `Make(data, len)` borrows `len` readable bytes starting at a non-null `data`.
 * - `FromCStr(c_str)` borrows the bytes before the first NUL of a non-null C string.
 * - `Len(self)` returns the number of bytes in the view.
 * - `IsEq(self, other)` tests whether both views have the same length and bytes.
 * - `IsNeq(self, other)` tests whether the lengths or bytes differ.
 * - `Comp(self, other)` returns the lexicographic order of the unsigned bytes. If one view
 *   is a proper prefix of the other, the shorter view sorts first.
 * - `Find(self, needle)` returns the first match's position, or `None`. An empty needle
 *   matches at position zero.
 * - `FindLast(self, needle)` returns the last match's position, or `None`. An empty needle
 *   matches at `Len(self)`.
 * - `FindChar(self, val)` returns the first position of the byte `val`, or `None`.
 * - `Contains(self, needle)` tests whether `Find` has a match.
 * - `StartsWith(self, prefix)` tests whether the view begins with `prefix`.
 * - `EndsWith(self, suffix)` tests whether the view ends with `suffix`.
 *   Empty prefixes and suffixes always match.
 * - `Slice(self, start, end)` borrows the half-open range `[start, end)` if
 *   `start <= end <= Len(self)`, or returns `None`.
 * - `SubStr(self, start, len)` borrows `len` bytes from `start` if they fit in the view,
 *   or returns `None`. A zero-length range may start at any position through `Len(self)`.
 *
 * This header defines Mini__Opt(Mini__USize) for search results and Mini__Opt(Mini__StrView)
 * for subviews. Use Mini__OptMethods with the corresponding payload type.
 */
Mini__DefineMethods(
    Mini__StrViewMethods,
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__StrView, Make, (const char *data, Mini__USize len), {
            return (Mini__StrView) {
                .data_ = data,
                .len_  = len,
            };
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__StrView, FromCStr, (const char *c_str), {
            return (Mini__StrView) {
                .data_ = c_str,
                .len_  = Mini__CStrMethods.Len(c_str),
            };
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__USize, Len, (const Mini__StrView *self), {
            return self->len_;
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1, 2)]]),
        bool, IsEq, (const Mini__StrView *self, const Mini__StrView *other), {
            return self->len_ == other->len_
                && Mini__MemComp(self->data_, other->data_, self->len_) == Mini__CompOrder__Equal;
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1, 2)]]),
        bool, IsNeq, (const Mini__StrView *self, const Mini__StrView *other), {
            return !Mini__MangleName_(Mini__StrViewMethods, IsEq)(self, other);
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1, 2)]]),
        Mini__CompOrder, Comp, (const Mini__StrView *self, const Mini__StrView *other), {
            const Mini__USize shared_len = self->len_ < other->len_ ? self->len_ : other->len_;
            const Mini__CompOrder order = Mini__MemComp(self->data_, other->data_, shared_len);

            if (order != Mini__CompOrder__Equal || self->len_ == other->len_) {
                return order;
            }

            return self->len_ < other->len_ ? Mini__CompOrder__Less : Mini__CompOrder__Greater;
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1, 2)]]),
        Mini__Opt(Mini__USize), Find, (const Mini__StrView *self, const Mini__StrView *needle), {
            if (needle->len_ == 0) {
                return Mini__OptMethods(Mini__USize).MakeSome(0);
            }
            if (needle->len_ > self->len_) {
                return Mini__OptMethods(Mini__USize).MakeNone();
            }

            const Mini__USize last_pos = self->len_ - needle->len_;
            for (Mini__USize pos = 0; pos <= last_pos; ++pos) {
                if (
                    Mini__MemComp(self->data_ + pos, needle->data_, needle->len_)
                    == Mini__CompOrder__Equal
                ) {
                    return Mini__OptMethods(Mini__USize).MakeSome(pos);
                }
            }

            return Mini__OptMethods(Mini__USize).MakeNone();
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1, 2)]]),
        Mini__Opt(Mini__USize), FindLast, (
            const Mini__StrView *self, const Mini__StrView *needle
        ), {
            if (needle->len_ == 0) {
                return Mini__OptMethods(Mini__USize).MakeSome(self->len_);
            }
            if (needle->len_ > self->len_) {
                return Mini__OptMethods(Mini__USize).MakeNone();
            }

            for (Mini__USize pos = self->len_ - needle->len_ + 1; pos != 0;) {
                --pos;
                if (
                    Mini__MemComp(self->data_ + pos, needle->data_, needle->len_)
                    == Mini__CompOrder__Equal
                ) {
                    return Mini__OptMethods(Mini__USize).MakeSome(pos);
                }
            }

            return Mini__OptMethods(Mini__USize).MakeNone();
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Opt(Mini__USize), FindChar, (const Mini__StrView *self, char val), {
            for (Mini__USize pos = 0; pos < self->len_; ++pos) {
                if (self->data_[pos] == val) {
                    return Mini__OptMethods(Mini__USize).MakeSome(pos);
                }
            }

            return Mini__OptMethods(Mini__USize).MakeNone();
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1, 2)]]),
        bool, Contains, (const Mini__StrView *self, const Mini__StrView *needle), {
            const Mini__Opt(Mini__USize) opt = Mini__StrViewMethods__Find_(self, needle);
            return Mini__OptMethods(Mini__USize).IsSome(&opt);
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1, 2)]]),
        bool, StartsWith, (const Mini__StrView *self, const Mini__StrView *prefix), {
            return prefix->len_ <= self->len_
                && Mini__MemComp(self->data_, prefix->data_, prefix->len_)
                == Mini__CompOrder__Equal;
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1, 2)]]),
        bool, EndsWith, (const Mini__StrView *self, const Mini__StrView *suffix), {
            if (suffix->len_ == 0) {
                return true;
            }
            if (suffix->len_ > self->len_) {
                return false;
            }

            const Mini__USize start = self->len_ - suffix->len_;
            return Mini__MemComp(self->data_ + start, suffix->data_, suffix->len_)
                == Mini__CompOrder__Equal;
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Opt(Mini__StrView), Slice, (
            const Mini__StrView *self, Mini__USize start, Mini__USize end
        ), {
            if (start > end) {
                return Mini__OptMethods(Mini__StrView).MakeNone();
            }

            return Mini__MangleName_(Mini__StrViewMethods, SubStr)(self, start, end - start);
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Opt(Mini__StrView), SubStr, (
            const Mini__StrView *self, Mini__USize start, Mini__USize len
        ), {
            if (start > self->len_ || len > self->len_ - start) {
                return Mini__OptMethods(Mini__StrView).MakeNone();
            }

            const char *data = start == 0 ? self->data_ : self->data_ + start;
            const Mini__StrView view = { .data_ = data, .len_ = len };
            return Mini__OptMethods(Mini__StrView).MakeSome(view);
        }
    )
);

#endif // Mini__StringH
