/** @file
 * @brief Panic, typed results, and optional values.
 */

#ifndef Mini__ErrorH_
#define Mini__ErrorH_

#include "Types.h"
#include "Macros.h"

#define Mini__PanicLoc_ "Panic at " __FILE__ ":" Mini__StringifyMacro(__LINE__) "\n"

[[noreturn]]
void Mini__Panic_(const char *loc, Mini__USize len);

/**
 * @brief Attempts to write the expansion's file and line to standard error, then aborts.
 * @see Mini__SysAbort
 */
#define Mini__Panic() Mini__Panic_(Mini__PanicLoc_, sizeof(Mini__PanicLoc_) - 1)

/**
 * @brief Names the result type defined for a success and error type pair.
 * @param T Single-token success type name.
 * @param E Single-token error type name.
 * @see Mini__DefineRes
 */
#define Mini__Res(T, E) \
    Mini__ConcatMacro(Mini__Res_, Mini__ConcatMacro(T, Mini__ConcatMacro(_, E)))

/**
 * @brief Accesses the read-only method table for a result type.
 * @param T Single-token success type name.
 * @param E Single-token error type name.
 *
 * - `MakeOk(val)` constructs a result containing a success value of type @p T.
 * - `MakeErr(err)` constructs a result containing an error value of type @p E.
 * - `IsOk(self)` tests whether the result contains a success value.
 * - `IsErr(self)` tests whether the result contains an error value.
 * - `GetOk(self)` returns a read-only pointer to the success value, or `nullptr` on an error.
 * - `GetErr(self)` returns a read-only pointer to the error value, or `nullptr` on success.
 * - `Unwrap(self)` returns the success value by value and panics on an error.
 * - `UnwrapOr(self, fallback)` returns the success value or the supplied fallback by value.
 *
 * Pass a non-null pointer to an initialized result as `self`. Pointers returned by `GetOk`
 * and `GetErr` borrow the payload and are valid while the result lives and holds that variant.
 * The call to `UnwrapOr` evaluates its fallback argument even when the result contains a
 * success value. `Unwrap` reports the location of the Mini__DefineRes expansion when it
 * panics.
 * @see Mini__DefineRes
 */
#define Mini__ResMethods(T, E) \
    Mini__ConcatMacro(Mini__ResMethods_, Mini__ConcatMacro(T, Mini__ConcatMacro(_, E)))

/**
 * @brief Defines a result type and its method table for a success and error type pair.
 * @param T Single-token success type name.
 * @param E Single-token error type name.
 *
 * Invoke once per pair in each translation unit that uses it, at file scope and with a
 * trailing semicolon. A shared header can provide the definition to multiple translation
 * units. Use typedefs for types spelled with multiple tokens.
 *
 * @code{.c}
 * #include <mini/Error.h>
 * Mini__DefineRes(Mini__USize, Mini__I32);
 *
 * void Example(void) {
 *     Mini__Res(Mini__USize, Mini__I32) res =
 *         Mini__ResMethods(Mini__USize, Mini__I32).MakeOk(42);
 *     Mini__USize size = Mini__ResMethods(Mini__USize, Mini__I32).Unwrap(&res);
 *     (void) size;
 * }
 * @endcode
 * @see Mini__Res, Mini__ResMethods
 */
#define Mini__DefineRes(T, E)                                                                   \
    Mini__DefineSumType(Mini__Res(T, E), (T, Ok, ok), (E, Err, err))                            \
    Mini__DefineMethods(                                                                        \
        Mini__ResMethods(T, E),                                                                 \
        (                                                                                       \
            ([[nodiscard]]),                                                                    \
            Mini__Res(T, E), MakeOk, (T val), {                                                 \
                return (Mini__Res(T, E)) {                                                      \
                    .tag_ = Mini__MangleName_(Mini__Res(T, E), Ok),                             \
                    .ok_ = val,                                                                 \
                };                                                                              \
            }                                                                                   \
        ),                                                                                      \
        (                                                                                       \
            ([[nodiscard]]),                                                                    \
            Mini__Res(T, E), MakeErr, (E err), {                                                \
                return (Mini__Res(T, E)) {                                                      \
                    .tag_ = Mini__MangleName_(Mini__Res(T, E), Err),                            \
                    .err_ = err,                                                                \
                };                                                                              \
            }                                                                                   \
        ),                                                                                      \
        (                                                                                       \
            ([[nodiscard, gnu::nonnull(1)]]),                                                   \
            bool, IsOk, (const Mini__Res(T, E) *self), {                                        \
                return self->tag_ == Mini__MangleName_(Mini__Res(T, E), Ok);                    \
            }                                                                                   \
        ),                                                                                      \
        (                                                                                       \
            ([[nodiscard, gnu::nonnull(1)]]),                                                   \
            bool, IsErr, (const Mini__Res(T, E) *self), {                                       \
                return self->tag_ == Mini__MangleName_(Mini__Res(T, E), Err);                   \
            }                                                                                   \
        ),                                                                                      \
        (                                                                                       \
            ([[nodiscard, gnu::nonnull(1)]]),                                                   \
            const T *, GetOk, (const Mini__Res(T, E) *self), {                                  \
                return Mini__MangleName_(Mini__ResMethods(T, E), IsOk)(self)                    \
                    ? &self->ok_                                                                \
                    : nullptr;                                                                  \
            }                                                                                   \
        ),                                                                                      \
        (                                                                                       \
            ([[nodiscard, gnu::nonnull(1)]]),                                                   \
            const E *, GetErr, (const Mini__Res(T, E) *self), {                                 \
                return Mini__MangleName_(Mini__ResMethods(T, E), IsErr)(self)                   \
                    ? &self->err_                                                               \
                    : nullptr;                                                                  \
            }                                                                                   \
        ),                                                                                      \
        (                                                                                       \
            ([[nodiscard, gnu::nonnull(1)]]),                                                   \
            T, Unwrap, (const Mini__Res(T, E) *self), {                                         \
                if (Mini__MangleName_(Mini__ResMethods(T, E), IsErr)(self)) {                   \
                    Mini__Panic();                                                              \
                }                                                                               \
                return self->ok_;                                                               \
            }                                                                                   \
        ),                                                                                      \
        (                                                                                       \
            ([[nodiscard, gnu::nonnull(1)]]),                                                   \
            T, UnwrapOr, (const Mini__Res(T, E) *self, T val), {                                \
                return Mini__MangleName_(Mini__ResMethods(T, E), IsOk)(self) ? self->ok_ : val; \
            }                                                                                   \
        )                                                                                       \
    )

/**
 * @brief Names the option type defined for a payload type.
 * @param T Single-token payload type name.
 * @see Mini__DefineOpt
 */
#define Mini__Opt(T) Mini__ConcatMacro(Mini__Opt_, T)

/**
 * @brief Accesses the read-only method table for an option type.
 * @param T Single-token payload type name.
 *
 * - `MakeSome(val)` constructs an option containing a value of type @p T.
 * - `MakeNone()` constructs an empty option.
 * - `IsSome(self)` tests whether the option contains a value.
 * - `IsNone(self)` tests whether the option is empty.
 * - `GetSome(self)` returns a read-only pointer to the payload, or `nullptr` if empty.
 * - `Unwrap(self)` returns the payload by value and panics if empty.
 * - `UnwrapOr(self, fallback)` returns the payload or the fallback by value.
 *
 * Pass a non-null pointer to an initialized option as `self`. `GetSome` borrows the payload
 * while the option lives and holds `Some`. `UnwrapOr` always evaluates the fallback argument.
 * `Unwrap` reports the location of the Mini__DefineOpt expansion when it panics.
 * @see Mini__DefineOpt
 */
#define Mini__OptMethods(T) Mini__ConcatMacro(Mini__OptMethods_, T)

/**
 * @brief Defines an option type and its method table for a payload type.
 * @param T Single-token payload type name.
 *
 * Invoke once per type in each translation unit that uses it, at file scope with a trailing
 * semicolon. A shared header can provide the definition to multiple translation units.
 * Use a typedef for types spelled with multiple tokens. A zero-initialized option is `None`.
 *
 * @code{.c}
 * #include <mini/Error.h>
 * Mini__DefineOpt(Mini__USize);
 *
 * void Example(void) {
 *     Mini__Opt(Mini__USize) opt = Mini__OptMethods(Mini__USize).MakeSome(42);
 *     Mini__USize size = Mini__OptMethods(Mini__USize).UnwrapOr(&opt, 0);
 *     (void) size;
 * }
 * @endcode
 * @see Mini__Opt, Mini__OptMethods
 */
#define Mini__DefineOpt(T)                                                                       \
    Mini__DefineSumType(Mini__Opt(T), (Mini__Byte, None, none), (T, Some, some))                 \
    Mini__DefineMethods(                                                                         \
        Mini__OptMethods(T),                                                                     \
        (                                                                                        \
            ([[nodiscard]]),                                                                     \
            Mini__Opt(T), MakeSome, (T val), {                                                   \
                return (Mini__Opt(T)) {                                                          \
                    .tag_ = Mini__MangleName_(Mini__Opt(T), Some),                               \
                    .some_ = val,                                                                \
                };                                                                               \
            }                                                                                    \
        ),                                                                                       \
        (                                                                                        \
            ([[nodiscard]]),                                                                     \
            Mini__Opt(T), MakeNone, (void), {                                                    \
                return (Mini__Opt(T)) {                                                          \
                    .tag_ = Mini__MangleName_(Mini__Opt(T), None),                               \
                    .none_ = 0,                                                                  \
                };                                                                               \
            }                                                                                    \
        ),                                                                                       \
        (                                                                                        \
            ([[nodiscard, gnu::nonnull(1)]]),                                                    \
            bool, IsSome, (const Mini__Opt(T) *self), {                                          \
                return self->tag_ == Mini__MangleName_(Mini__Opt(T), Some);                      \
            }                                                                                    \
        ),                                                                                       \
        (                                                                                        \
            ([[nodiscard, gnu::nonnull(1)]]),                                                    \
            bool, IsNone, (const Mini__Opt(T) *self), {                                          \
                return self->tag_ == Mini__MangleName_(Mini__Opt(T), None);                      \
            }                                                                                    \
        ),                                                                                       \
        (                                                                                        \
            ([[nodiscard, gnu::nonnull(1)]]),                                                    \
            const T *, GetSome, (const Mini__Opt(T) *self), {                                    \
                return Mini__MangleName_(Mini__OptMethods(T), IsSome)(self)                      \
                    ? &self->some_                                                               \
                    : nullptr;                                                                   \
            }                                                                                    \
        ),                                                                                       \
        (                                                                                        \
            ([[nodiscard, gnu::nonnull(1)]]),                                                    \
            T, Unwrap, (const Mini__Opt(T) *self), {                                             \
                if (!Mini__MangleName_(Mini__OptMethods(T), IsSome)(self)) {                     \
                    Mini__Panic();                                                               \
                }                                                                                \
                return self->some_;                                                              \
            }                                                                                    \
        ),                                                                                       \
        (                                                                                        \
            ([[nodiscard, gnu::nonnull(1)]]),                                                    \
            T, UnwrapOr, (const Mini__Opt(T) *self, T val), {                                    \
                return Mini__MangleName_(Mini__OptMethods(T), IsSome)(self) ? self->some_ : val; \
            }                                                                                    \
        )                                                                                        \
    )

#endif // Mini__ErrorH_
