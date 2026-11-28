/** @file
 * @brief Preprocessing helpers for tagged unions and method tables.
 */

#ifndef Mini__MacrosH_
#define Mini__MacrosH_

#define Mini__ConcatMacro_(A, B) A##B

/**
 * @brief Expands two arguments and pastes their adjoining tokens.
 * @param A Left argument.
 * @param B Right argument.
 * @return The pasted token for two single-token arguments. The paste must form a valid token.
 */
#define Mini__ConcatMacro(A, B)  Mini__ConcatMacro_(A, B)

#define Mini__StringifyMacro_(X) #X

/**
 * @brief Expands an argument and converts the resulting tokens to a string literal.
 * @param X Argument to expand and stringify.
 */
#define Mini__StringifyMacro(X)  Mini__StringifyMacro_(X)

/**
 * @brief Substitutes the variadic arguments as a token sequence.
 *
 * Place the parentheses of a tuple directly after the macro name to expose the tuple contents.
 * For example, `Mini__UnwrapMacro(a, b)` expands to `a, b`.
 */
#define Mini__UnwrapMacro(...) __VA_ARGS__

#define Mini__MangleName_(Prefix, Name) \
    Mini__ConcatMacro(Prefix, Mini__ConcatMacro(__, Mini__ConcatMacro(Name, _)))

#define Mini__MangleVarName_(Var) Mini__ConcatMacro(Var, _)

#define Mini__GetTag_(Type, Tag, Var) Tag

#define Mini__MakeTagField_(Name, Tuple) Mini__MangleName_(Name, Mini__GetTag_ Tuple),

#define Mini__MakeVarField_(Name, Tuple) Mini__MakeVarFieldImpl_ Tuple

#define Mini__MakeVarFieldImpl_(Type, Tag, Var) Type Mini__MangleVarName_(Var);

#define Mini__Eval_(...)  Mini__Eval1_(Mini__Eval1_(Mini__Eval1_(__VA_ARGS__)))
#define Mini__Eval1_(...) Mini__Eval2_(Mini__Eval2_(Mini__Eval2_(__VA_ARGS__)))
#define Mini__Eval2_(...) Mini__Eval3_(Mini__Eval3_(Mini__Eval3_(__VA_ARGS__)))

#define Mini__Eval3_(...) __VA_ARGS__

#define Mini__Parens_ ()

#define Mini__ForEachAgain_() Mini__ForEachImpl_

#define Mini__ForEachImpl_(Macro, Name, First, ...) \
    Macro(Name, First) __VA_OPT__(Mini__ForEachAgain_ Mini__Parens_(Macro, Name, __VA_ARGS__))

#define Mini__ForEach_(Macro, Name, ...) \
    __VA_OPT__(Mini__Eval_(Mini__ForEachImpl_(Macro, Name, __VA_ARGS__)))

/**
 * @brief Declares a typedef and struct for a tagged union.
 * @param Name Identifier used for both the struct tag and the typedef.
 *
 * Pass one or more `(Type, Tag, Var)` triples after @p Name. Each triple defines an enumerator
 * `Name__Tag_` and a union member `Var_` of the specified type. Set `tag_` to the matching
 * enumerator when storing a payload and inspect it before reading the union. Include
 * `<mini/Types.h>` before expanding this macro so the generated struct can use Mini__Byte.
 *
 * @code{.c}
 * #include <mini/Types.h>
 * Mini__DefineSumType(Value, (Mini__I32, Integer, integer), (Mini__F32, Real, real))
 * Value val = { .tag_ = Value__Integer_, .integer_ = 42 };
 * @endcode
 */
#define Mini__DefineSumType(Name, ...)                                        \
    typedef struct Name {                                                     \
        enum { Mini__ForEach_(Mini__MakeTagField_, Name, __VA_ARGS__) } tag_; \
        union {                                                               \
            Mini__Byte sum_type_dummy_;                                       \
            Mini__ForEach_(Mini__MakeVarField_, Name, __VA_ARGS__)            \
        };                                                                    \
    } Name;

#define Mini__MakeMethodDeclaration_(Table, Tuple) \
    Mini__ExpandMethodFunction_(Mini__EndMethodDeclaration_, Table, Mini__UnwrapMacro Tuple)

#define Mini__MakeMethodDefinition_(Table, Tuple) \
    Mini__ExpandMethodFunction_(Mini__UnwrapMacro, Table, Mini__UnwrapMacro Tuple)

#define Mini__ExpandMethodFunction_(...) Mini__MakeMethodFunctionImpl_(__VA_ARGS__)

#define Mini__EndMethodDeclaration_(...) ;

// The variadic tail preserves commas within the braced function body.
#define Mini__MakeMethodFunctionImpl_(End, Table, Attribs, Ret, Name, Args, ...) \
    static inline Ret Mini__MangleName_(Table, Name) Args End(__VA_ARGS__)

#define Mini__MakeMethodField_(Table, Tuple) Mini__MakeMethodFieldImpl_ Tuple

#define Mini__MakeMethodFieldImpl_(Attribs, Ret, Name, Args, ...) \
    Mini__UnwrapMacro Attribs Ret (*Name) Args;

#define Mini__GetMethodName_(Attribs, Ret, Name, Args, ...) Name

#define Mini__MakeMethodEntry_(Table, Tuple) \
    Mini__MakeMethodEntryImpl_(Table, Mini__GetMethodName_ Tuple)

#define Mini__MakeMethodEntryImpl_(Table, Name) .Name = Mini__MangleName_(Table, Name),

/**
 * @brief Defines static inline functions and a read-only table of pointers to them.
 * @param Table Identifier for the table, also used as the prefix for function names.
 *
 * Invoke at file scope with one or more `(Attribs, Ret, Name, Args, Impl)` tuples and a
 * trailing semicolon. Wrap field attributes in parentheses, or use `()` for no attributes.
 * Pass a parenthesized parameter list, using `(void)` for no parameters, and a braced function
 * body. Use a typedef for return types that need a complex declarator.
 *
 * Call methods as `Table.Name(...)`, including from bodies in the same table.
 * The table is declared before the method bodies and initialized after them.
 *
 * @code{.c}
 * Mini__DefineMethods(CounterMethods,
 *     (([[nodiscard]]), int, Add, (int val, int delta), {
 *         return val + delta;
 *     })
 * );
 * @endcode
 */
#define Mini__DefineMethods(Table, ...)                              \
    Mini__ForEach_(Mini__MakeMethodDeclaration_, Table, __VA_ARGS__) \
    [[maybe_unused]] static const struct {                           \
        Mini__ForEach_(Mini__MakeMethodField_, Table, __VA_ARGS__)   \
    } Table;                                                         \
    Mini__ForEach_(Mini__MakeMethodDefinition_, Table, __VA_ARGS__)  \
    static typeof(Table) Table = {                                   \
        Mini__ForEach_(Mini__MakeMethodEntry_, Table, __VA_ARGS__)   \
    }

#endif // Mini__MacrosH_
