#include "mini/MacrosNoNamespace.h"

// clang-format off
DefineMethods(
    ParityMethods,
    ((), IsEven, (unsigned int val), bool, {
        return val == 0 || ParityMethods__IsOdd_(val - 1);
    }),
    ((), IsOdd, (unsigned int val), bool, {
        return val != 0 && ParityMethods__IsEven_(val - 1);
    })
);
// clang-format on

int Main(void) {
    return ParityMethods.IsEven(4) && ParityMethods.IsOdd(5) ? 0 : 1;
}
