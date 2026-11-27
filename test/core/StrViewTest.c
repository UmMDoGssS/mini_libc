#include "mini/StrNoNamespace.h"
#include "mini/ErrorNoNamespace.h"
#include "mini/TypesNoNamespace.h"

static bool CheckConstruction(void) {
    const char data[] = { 'a', '\0', 'b', '\0' };
    const StrView sized = StrViewMethods.Make(data, 3);
    const StrView c_str = StrViewMethods.FromCStr(data);
    const StrView empty = {};

    return StrViewMethods.Len(&sized)
        == 3
        && StrViewMethods.Len(&c_str)
        == 1
        && StrViewMethods.Len(&empty)
        == 0;
}

static bool CheckOrder(const StrView *left, const StrView *right, CompOrder expected) {
    const bool equal = expected == CompOrder__Equal;
    return StrViewMethods.IsEq(left, right)
        == equal
        && StrViewMethods.IsNeq(left, right)
        == !equal
        && StrViewMethods.Comp(left, right)
        == expected;
}

static bool CheckComparison(void) {
    const char data[] = { 'a', '\0', (char) 0x80 };
    const char equal_data[] = { 'a', '\0', (char) 0x80 };
    const char lower_data[] = { 'a', '\0', 0x7f };
    const StrView view = StrViewMethods.Make(data, sizeof(data));
    const StrView equal = StrViewMethods.Make(equal_data, sizeof(equal_data));
    const StrView lower = StrViewMethods.Make(lower_data, sizeof(lower_data));
    const StrView prefix = StrViewMethods.Make(data, 2);
    const StrView higher_first_byte = StrViewMethods.Make(data + 2, 1);
    const StrView empty = {};
    const StrView empty_c_str = StrViewMethods.FromCStr("");

    return CheckOrder(&view, &equal, CompOrder__Equal)
        && CheckOrder(&view, &lower, CompOrder__Greater)
        && CheckOrder(&lower, &view, CompOrder__Less)
        && CheckOrder(&prefix, &view, CompOrder__Less)
        && CheckOrder(&view, &prefix, CompOrder__Greater)
        && CheckOrder(&higher_first_byte, &view, CompOrder__Greater)
        && CheckOrder(&empty, &empty_c_str, CompOrder__Equal)
        && CheckOrder(&empty, &view, CompOrder__Less);
}

enum { NoPos = -1 };

static bool CheckPos(Opt(USize) opt, ISize expected) {
    const USize *pos = OptMethods(USize).GetSome(&opt);
    if (expected == NoPos) {
        return pos == nullptr;
    }

    return pos != nullptr && *pos == (USize) expected;
}

static bool CheckSearch(void) {
    const StrView view = StrViewMethods.FromCStr("ababa");
    const StrView repeated = StrViewMethods.FromCStr("aba");
    const StrView middle = StrViewMethods.FromCStr("bab");
    const StrView first_only = StrViewMethods.FromCStr("abab");
    const StrView last_only = StrViewMethods.FromCStr("baba");
    const StrView missing = StrViewMethods.FromCStr("aa");
    const StrView longer = StrViewMethods.FromCStr("ababab");
    const StrView empty = {};
    const struct {
        const StrView *self;
        const StrView *needle;
        ISize first;
        ISize last;
    } cases[] = {
        { &view, &repeated, 0, 2 },
        { &view, &middle, 1, 1 },
        { &view, &first_only, 0, 0 },
        { &view, &last_only, 1, 1 },
        { &view, &view, 0, 0 },
        { &view, &empty, 0, 5 },
        { &view, &missing, NoPos, NoPos },
        { &view, &longer, NoPos, NoPos },
        { &empty, &empty, 0, 0 },
        { &empty, &view, NoPos, NoPos },
    };

    for (USize i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const StrView *self = cases[i].self;
        const StrView *needle = cases[i].needle;
        const bool contains = cases[i].first != NoPos;
        if (!CheckPos(StrViewMethods.Find(self, needle), cases[i].first)
            || !CheckPos(StrViewMethods.FindLast(self, needle), cases[i].last)
            || StrViewMethods.Contains(self, needle)
            != contains) {
            return false;
        }
    }

    return true;
}

static bool CheckBinarySearch(void) {
    const char data[] = { 'x', '\0', (char) 0x80, 'x', '\0', 'z' };
    const char needle_data[] = { 'x', '\0' };
    const StrView view = StrViewMethods.Make(data, sizeof(data));
    const StrView needle = StrViewMethods.Make(needle_data, sizeof(needle_data));
    const StrView empty = {};

    return CheckPos(StrViewMethods.Find(&view, &needle), 0)
        && CheckPos(StrViewMethods.FindLast(&view, &needle), 3)
        && CheckPos(StrViewMethods.FindChar(&view, 'x'), 0)
        && CheckPos(StrViewMethods.FindChar(&view, '\0'), 1)
        && CheckPos(StrViewMethods.FindChar(&view, (char) 0x80), 2)
        && CheckPos(StrViewMethods.FindChar(&view, 'z'), 5)
        && CheckPos(StrViewMethods.FindChar(&view, 'q'), NoPos)
        && CheckPos(StrViewMethods.FindChar(&empty, '\0'), NoPos);
}

static bool CheckBoundaries(void) {
    const StrView view = StrViewMethods.FromCStr("ababa");
    const StrView prefix = StrViewMethods.FromCStr("ab");
    const StrView suffix = StrViewMethods.FromCStr("ba");
    const StrView longer = StrViewMethods.FromCStr("ababab");
    const StrView empty = {};

    return StrViewMethods.StartsWith(&view, &prefix)
        && StrViewMethods.EndsWith(&view, &suffix)
        && !StrViewMethods.StartsWith(&view, &suffix)
        && !StrViewMethods.EndsWith(&view, &prefix)
        && StrViewMethods.StartsWith(&view, &view)
        && StrViewMethods.EndsWith(&view, &view)
        && !StrViewMethods.StartsWith(&view, &longer)
        && !StrViewMethods.EndsWith(&view, &longer)
        && StrViewMethods.StartsWith(&view, &empty)
        && StrViewMethods.EndsWith(&view, &empty)
        && StrViewMethods.StartsWith(&empty, &empty)
        && StrViewMethods.EndsWith(&empty, &empty)
        && !StrViewMethods.StartsWith(&empty, &prefix)
        && !StrViewMethods.EndsWith(&empty, &suffix);
}

static bool CheckSubview(Opt(StrView) opt, const char *data, USize len) {
    const StrView *view = OptMethods(StrView).GetSome(&opt);
    return view != nullptr && view->data_ == data && StrViewMethods.Len(view) == len;
}

static bool CheckValidSubranges(void) {
    const char data[] = { 'a', '\0', 'b', 'c' };
    const StrView view = StrViewMethods.Make(data, sizeof(data));
    const StrView empty = {};
    const struct {
        USize start;
        USize end;
    } ranges[] = {
        { 0, sizeof(data) },
        { 1, 3 },
        { 2, 2 },
        { sizeof(data), sizeof(data) },
    };

    for (USize i = 0; i < sizeof(ranges) / sizeof(ranges[0]); ++i) {
        const USize start = ranges[i].start;
        const USize end = ranges[i].end;
        const USize len = end - start;
        if (!CheckSubview(StrViewMethods.Slice(&view, start, end), data + start, len)
            || !CheckSubview(StrViewMethods.SubStr(&view, start, len), data + start, len)) {
            return false;
        }
    }

    return CheckSubview(StrViewMethods.Slice(&empty, 0, 0), nullptr, 0)
        && CheckSubview(StrViewMethods.SubStr(&empty, 0, 0), nullptr, 0);
}

static bool CheckInvalidSubranges(void) {
    const StrView view = StrViewMethods.FromCStr("abcd");
    const Opt(StrView) reversed = StrViewMethods.Slice(&view, 3, 2);
    const Opt(StrView) past_end = StrViewMethods.Slice(&view, 3, 5);
    const Opt(StrView) past_start = StrViewMethods.SubStr(&view, 5, 0);
    const Opt(StrView) too_long = StrViewMethods.SubStr(&view, 4, 1);
    const Opt(StrView) wraps = StrViewMethods.SubStr(&view, 1, __SIZE_MAX__);

    return OptMethods(StrView).IsNone(&reversed)
        && OptMethods(StrView).IsNone(&past_end)
        && OptMethods(StrView).IsNone(&past_start)
        && OptMethods(StrView).IsNone(&too_long)
        && OptMethods(StrView).IsNone(&wraps);
}

static bool CheckOutOfRange(const StrView *view, USize idx) {
    const Opt(char) opt = StrViewMethods.At(view, idx);
    return OptMethods(char).IsNone(&opt) && StrViewMethods.Get(view, idx) == nullptr;
}

static bool CheckIndexing(void) {
    const char data[] = { 'x', 'a', '\0', 'b', 'y' };
    const char *src = data + 1;
    const USize len = 3;
    const StrView view = StrViewMethods.Make(src, len);
    const StrView empty = {};

    static_assert(
        __builtin_types_compatible_p(typeof(StrViewMethods.Get(&view, 0)), const char *),
        "StrView.Get returns a pointer to a const byte"
    );

    for (USize idx = 0; idx < len; ++idx) {
        const Opt(char) opt = StrViewMethods.At(&view, idx);
        const char *val = OptMethods(char).GetSome(&opt);
        const char *ptr = StrViewMethods.Get(&view, idx);
        if (val == nullptr || *val != src[idx] || ptr != &src[idx]) {
            return false;
        }
    }

    return CheckOutOfRange(&view, len)
        && CheckOutOfRange(&view, __SIZE_MAX__)
        && CheckOutOfRange(&empty, 0);
}

int Main(void) {
    if (!CheckConstruction()) {
        return 1;
    }
    if (!CheckComparison()) {
        return 2;
    }
    if (!CheckSearch()) {
        return 3;
    }
    if (!CheckBinarySearch()) {
        return 4;
    }
    if (!CheckBoundaries()) {
        return 5;
    }
    if (!CheckValidSubranges()) {
        return 6;
    }
    if (!CheckInvalidSubranges()) {
        return 7;
    }
    if (!CheckIndexing()) {
        return 8;
    }

    return 0;
}
