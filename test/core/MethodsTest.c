#include "mini/MacrosNoNamespace.h"

// clang-format off
DefineMethods(
    ParityMethods,
    ((), bool, IsEven, (unsigned int val), {
        return val == 0 || ParityMethods__IsOdd_(val - 1);
    }),
    ((), bool, IsOdd, (unsigned int val), {
        return val != 0 && ParityMethods__IsEven_(val - 1);
    })
);
// clang-format on

int Main(void) {
    return ParityMethods.IsEven(4) && ParityMethods.IsOdd(5) ? 0 : 1;
}
