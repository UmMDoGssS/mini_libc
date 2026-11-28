/** @file
 * @brief NUL-terminated strings, borrowed views, and owned strings.
 */

#ifndef Mini__StringH
#define Mini__StringH

#include "mini/Types.h"
#include "mini/Macros.h"
#include "mini/Mem.h"
#include "mini/Error.h"

/** @brief Nullable pointer to a writable NUL-terminated string. */
typedef char *Mini__CStr;
Mini__DefineRes(Mini__CStr, Mini__MemAllocError);
Mini__DefineOpt(char);

/**
 * @brief Methods for nullable NUL-terminated strings.
 *
 * The length, indexing, and copy methods borrow their input for the call. A non-null input
 * must be readable through the first NUL. `At` and `Get` use zero-based byte indices before
 * that NUL. An empty string or `nullptr` has no valid indices.
 *
 * - `Len(self)` counts bytes before the first NUL. `TrueLen(self)` includes that NUL.
 *   Both return zero for `nullptr`.
 * - `New(src)` returns a `Mini__Res(Mini__CStr, Mini__MemAllocError)`. For a non-null
 *   input it returns an owned, writable copy through the first NUL or an allocation error.
 *   `New("")` allocates one NUL byte. `New(nullptr)` succeeds with `nullptr`.
 * - `At(self, idx)` returns a `Mini__Opt(char)` with a copy of the byte at `idx`, or `None`
 *   if `idx` is out of range.
 * - `Get(self, idx)` returns a borrowed `char *` to the byte at `idx`, or `nullptr` if `idx`
 *   is out of range. Use the pointer while the backing storage is valid. Write through it
 *   only if that storage is writable.
 * - `Drop(self)` takes the non-null address of a `Mini__CStr` holding an owned allocation
 *   or `nullptr`. It releases any allocation and writes `nullptr` to `*self`. It is safe
 *   to call `Drop` again on the same variable.
 */
Mini__DefineMethods(
    Mini__CStrMethods,
    (
        ([[nodiscard]]),
        Mini__Res(Mini__CStr, Mini__MemAllocError), New, (const char *src), {
            Mini__USize len = Mini__CStrMethods.TrueLen(src);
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
    ),
    (
        ([[nodiscard]]),
        Mini__USize, Len, (const char *self), {
            if (!self) {
                return 0;
            }

            Mini__USize len = 0;

            while (self[len] != '\0') {
                ++len;
            }

            return len;
        }
    ),
    (
        ([[nodiscard]]),
        Mini__USize, TrueLen, (const char *self), {
            if (!self) {
                return 0;
            }

            return Mini__CStrMethods.Len(self) + 1;
        }
    ),
    (
        ([[nodiscard]]),
        Mini__Opt(char), At, (const char *self, Mini__USize idx), {
            if (idx >= Mini__CStrMethods.Len(self)) {
                return Mini__OptMethods(char).MakeNone();
            }

            return Mini__OptMethods(char).MakeSome(self[idx]);
        }
    ),
    (
        ([[nodiscard]]),
        char *, Get, (char *self, Mini__USize idx), {
            if (idx >= Mini__CStrMethods.Len(self)) {
                return nullptr;
            }

            return &self[idx];
        }
    ),
    (
        ([[gnu::nonnull(1)]]),
        void, Drop, (Mini__CStr *self), {
            Mini__MemFree(*self);
            *self = nullptr;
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
 * Lengths and positions are measured in bytes, and positions are zero-based. `At` and `Get`
 * accept positions below `Len(self)`, including the positions of embedded NUL bytes.
 *
 * - `Make(data, len)` borrows `len` readable bytes starting at a non-null `data`.
 * - `FromCStr(c_str)` borrows the bytes before the first NUL of a non-null C string.
 * - `Len(self)` returns the number of bytes in the view.
 * - `At(self, idx)` returns a `Mini__Opt(char)` with a copy of the byte at `idx`, or `None`
 *   if `idx` is out of range.
 * - `Get(self, idx)` returns a borrowed `const char *` to the byte at `idx`, or `nullptr`
 *   if `idx` is out of range. Use the pointer while the backing storage is valid.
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
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Opt(char), At, (const Mini__StrView *self, Mini__USize idx), {
            if (idx >= self->len_) {
                return Mini__OptMethods(char).MakeNone();
            }

            return Mini__OptMethods(char).MakeSome(self->data_[idx]);
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        const char *, Get, (const Mini__StrView *self, Mini__USize idx), {
            if (idx >= self->len_) {
                return nullptr;
            }

            return &self->data_[idx];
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
            return !Mini__StrViewMethods.IsEq(self, other);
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
            const Mini__Opt(Mini__USize) opt = Mini__StrViewMethods.Find(self, needle);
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

            return Mini__StrViewMethods.SubStr(self, start, end - start);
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

/** @brief Heap storage for a long Mini__Str. */
typedef struct Mini__Str__Long_ {
    char *data_;      /**< Owned heap allocation. */
    Mini__USize cap_; /**< Capacity in bytes, at least the payload length. */
} Mini__Str__Long_;

/**
 * @brief Owned byte string with an explicit length.
 *
 * `len_` stores the payload length in bytes for both storage forms and selects the active
 * union member. On Linux x86-64, lengths up to 16 bytes use `short_str_`. Longer strings use
 * `long_str_`, which holds the heap pointer and capacity. A length change across the inline
 * limit requires moving the payload to the other storage form. The payload may contain
 * NUL bytes.
 *
 * Treat assignment of a heap-backed string or its successful constructor result as an
 * ownership transfer. Continue using the destination and release it with
 * `Mini__StrMethods.Drop`.
 */
typedef struct Mini__Str {
    union {
        char short_str_[sizeof(Mini__Str__Long_)];
        Mini__Str__Long_ long_str_;
    };
    Mini__USize len_; /**< Payload length in bytes. */
} Mini__Str;

Mini__DefineRes(Mini__Str, Mini__MemAllocError);
Mini__DefineOpt(Mini__MemAllocError);

/**
 * @brief Methods for Mini__Str.
 *
 * `At` and `Get` accept zero-based byte indices below `len_`, including the positions of
 * embedded NUL bytes.
 *
 * - `MakeEmpty()` returns an empty inline string.
 * - `NewFromCStr(c_str)` copies the bytes before the first NUL. Pass a non-null pointer
 *   to storage readable through that NUL.
 * - `NewFromView(view)` copies exactly the view's length, including any NUL bytes. Pass
 *   a non-null pointer to an initialized view. A zero-initialized view yields an empty string.
 * - `NewCopy(other)` returns an independent copy of the payload. On success or failure,
 *   `other` remains usable.
 * - `NewAcquire(other)` transfers ownership and resets `*other` to empty. It reuses the
 *   existing heap allocation and capacity for long strings. The operation is allocation-free.
 *   For inline strings, obtain pointers into the returned string's own storage.
 * - `Copy(self, other)` replaces `*self` with an independent copy of the payload in `*other`,
 *   including embedded NUL bytes. It returns `Mini__Opt(Mini__MemAllocError)` with `None` on
 *   success or `Some(err)` on allocation failure. On success, it releases any old heap storage
 *   owned by `self`. On failure, both strings retain their contents and storage. Self-copy
 *   preserves the payload and may allocate a new buffer.
 * - `Acquire(self, other)` releases any old heap storage owned by `self`, transfers ownership
 *   from `*other`, and resets `*other` to empty. It requires no allocation and preserves the
 *   source's heap buffer and capacity. Pointers into a heap source then refer to the buffer
 *   owned by `self`. For an inline source, obtain pointers into the destination's storage.
 *   Self-acquire preserves the string's contents and storage.
 * - `IsShort(self)` tests whether the string uses inline storage.
 * - `IsLong(self)` tests whether the string owns a heap allocation.
 * - `At(self, idx)` returns a `Mini__Opt(char)` with a copy of the byte at `idx`, or `None`
 *   if `idx` is out of range.
 * - `Get(self, idx)` returns a borrowed, writable `char *` to the byte at `idx`, or `nullptr`
 *   if `idx` is out of range. Use the pointer while the string's storage is valid. Discard
 *   pointers into the previous contents of `self` after a successful `Copy`, an `Acquire`
 *   from a distinct string, or `Drop`.
 * - `Drop(self)` releases any heap allocation and resets the string to empty. It is safe
 *   to drop the same empty string again.
 *
 * The copying constructors borrow their inputs for the call and return
 * `Mini__Res(Mini__Str, Mini__MemAllocError)` with an owned copy or an allocation error.
 * Pass a non-null pointer to an initialized string as `self` or `other`.
 */
Mini__DefineMethods(
    Mini__StrMethods,
    (
        ([[nodiscard]]),
        Mini__Str, MakeEmpty, (), {
            return (Mini__Str) {
                .short_str_ = { 0 },
                .len_ = 0,
            };
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Res(Mini__Str, Mini__MemAllocError), NewFromCStr, (const char *c_str), {
            Mini__USize len = Mini__CStrMethods.Len(c_str);

            if (len <= sizeof(Mini__Str__Long_)) {
                Mini__Str self = Mini__StrMethods.MakeEmpty();
                Mini__MemCopy(self.short_str_, c_str, len);
                self.len_ = len;
                return Mini__ResMethods(Mini__Str, Mini__MemAllocError).MakeOk(self);
            }

            Mini__MemAllocRes alloc_res = Mini__MemAllocFilled(1, len, c_str);

            if (Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).IsErr(&alloc_res)) {
                return Mini__ResMethods(Mini__Str, Mini__MemAllocError).MakeErr(
                    *Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).GetErr(&alloc_res)
                );
            }

            char *data = *Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).GetOk(&alloc_res);

            return Mini__ResMethods(Mini__Str, Mini__MemAllocError).MakeOk((Mini__Str) {
                .long_str_.data_ = data,
                .long_str_.cap_ = len,
                .len_ = len,
            });
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Res(Mini__Str, Mini__MemAllocError), NewFromView, (const Mini__StrView *view), {
            Mini__USize len = Mini__StrViewMethods.Len(view);

            if (len <= sizeof(Mini__Str__Long_)) {
                Mini__Str self = Mini__StrMethods.MakeEmpty();
                Mini__MemCopy(self.short_str_, view->data_, len);
                self.len_ = len;
                return Mini__ResMethods(Mini__Str, Mini__MemAllocError).MakeOk(self);
            }

            Mini__MemAllocRes alloc_res = Mini__MemAllocFilled(1, len, view->data_);

            if (Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).IsErr(&alloc_res)) {
                return Mini__ResMethods(Mini__Str, Mini__MemAllocError).MakeErr(
                    *Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).GetErr(&alloc_res)
                );
            }

            char *data = *Mini__ResMethods(Mini__MemPtr, Mini__MemAllocError).GetOk(&alloc_res);

            return Mini__ResMethods(Mini__Str, Mini__MemAllocError).MakeOk((Mini__Str) {
                .long_str_.data_ = data,
                .long_str_.cap_ = len,
                .len_ = len,
            });
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Res(Mini__Str, Mini__MemAllocError), NewCopy, (const Mini__Str *other), {
            const char *data = Mini__StrMethods.IsShort(other)
                ? other->short_str_
                : other->long_str_.data_;
            const Mini__StrView view = Mini__StrViewMethods.Make(data, other->len_);
            return Mini__StrMethods.NewFromView(&view);
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Str, NewAcquire, (Mini__Str *other), {
            const Mini__Str self = *other;
            *other = Mini__StrMethods.MakeEmpty();
            return self;
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Opt(Mini__MemAllocError), Copy, (
            Mini__Str *self,
            const Mini__Str *other
        ), {
            Mini__Res(Mini__Str, Mini__MemAllocError) res = Mini__StrMethods.NewCopy(other);

            if (Mini__ResMethods(Mini__Str, Mini__MemAllocError).IsErr(&res)) {
                return Mini__OptMethods(Mini__MemAllocError).MakeSome(
                    *Mini__ResMethods(Mini__Str, Mini__MemAllocError).GetErr(&res)
                );
            }

            if (Mini__StrMethods.IsLong(self)) {
                Mini__MemFree(self->long_str_.data_);
            }

            *self = *Mini__ResMethods(Mini__Str, Mini__MemAllocError).GetOk(&res);
            return Mini__OptMethods(Mini__MemAllocError).MakeNone();
        }
    ),
    (
        ([[gnu::nonnull(1)]]),
        void, Acquire, (Mini__Str *self, Mini__Str *other), {
            if (self == other) {
                return;
            }

            if (Mini__StrMethods.IsLong(self)) {
                Mini__MemFree(self->long_str_.data_);
            }

            *self = *other;
            *other = Mini__StrMethods.MakeEmpty();
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        bool, IsShort, (const Mini__Str *self), {
            return self->len_ <= sizeof(Mini__Str__Long_);
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        bool, IsLong, (const Mini__Str *self), {
            return self->len_ > sizeof(Mini__Str__Long_);
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        Mini__Opt(char), At, (const Mini__Str *self, Mini__USize idx), {
            if (idx >= self->len_) {
                return Mini__OptMethods(char).MakeNone();
            }

            return Mini__StrMethods.IsShort(self)
                ? Mini__OptMethods(char).MakeSome(self->short_str_[idx])
                : Mini__OptMethods(char).MakeSome(self->long_str_.data_[idx]);
        }
    ),
    (
        ([[nodiscard, gnu::nonnull(1)]]),
        char *, Get, (Mini__Str *self, Mini__USize idx), {
            if (idx >= self->len_) {
                return nullptr;
            }

            return Mini__StrMethods.IsShort(self)
                ? &self->short_str_[idx]
                : &self->long_str_.data_[idx];
        }
    ),
    (
        ([[gnu::nonnull(1)]]),
        void, Drop, (Mini__Str *self), {
            if (Mini__StrMethods.IsLong(self)) {
                Mini__MemFree(self->long_str_.data_);
            }

            *self = Mini__StrMethods.MakeEmpty();
        }
    )
);

#endif // Mini__StringH
