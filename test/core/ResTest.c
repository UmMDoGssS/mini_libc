#include "ResTestFixture.h"

int Main(void) {
    TestRes ok;
    MakeOk(&ok);

    const TestRes *ok_view = &ok;
    const TestRes err = Mini__ResMethods(ResPayload, Mini__I32).MakeErr(7);

    if (!Mini__ResMethods(ResPayload, Mini__I32).IsOk(ok_view) ||
        Mini__ResMethods(ResPayload, Mini__I32).IsErr(ok_view) ||
        Mini__ResMethods(ResPayload, Mini__I32).IsOk(&err) ||
        !Mini__ResMethods(ResPayload, Mini__I32).IsErr(&err)) {
        return 1;
    }

    const ResPayload *ok_payload = Mini__ResMethods(ResPayload, Mini__I32).GetOk(ok_view);
    const Mini__I32 *err_payload = Mini__ResMethods(ResPayload, Mini__I32).GetErr(&err);
    if (ok_payload != &ok.ok_ || err_payload != &err.err_ || *err_payload != 7 ||
        Mini__ResMethods(ResPayload, Mini__I32).GetOk(&err) != nullptr ||
        Mini__ResMethods(ResPayload, Mini__I32).GetErr(ok_view) != nullptr) {
        return 2;
    }

    ResPayload fallback;
    for (Mini__USize i = 0; i < sizeof(fallback.bytes); ++i) {
        fallback.bytes[i] = (Mini__Byte) (i + 1);
    }

    ResPayload unwrapped = Mini__ResMethods(ResPayload, Mini__I32).Unwrap(ok_view);
    ResPayload ok_or = Mini__ResMethods(ResPayload, Mini__I32).UnwrapOr(ok_view, fallback);
    ResPayload err_or = Mini__ResMethods(ResPayload, Mini__I32).UnwrapOr(&err, fallback);

    for (Mini__USize i = 0; i < sizeof(fallback.bytes); ++i) {
        Mini__Byte expected = (Mini__Byte) i;
        if (ok_payload->bytes[i] != expected || unwrapped.bytes[i] != expected ||
            ok_or.bytes[i] != expected || err_or.bytes[i] != (Mini__Byte) (i + 1)) {
            return 3;
        }
    }

    return 0;
}
