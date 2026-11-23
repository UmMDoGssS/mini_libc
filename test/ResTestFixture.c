#include "ResTestFixture.h"

void MakeOk(TestRes *res) {
    ResPayload payload;
    for (Mini__USize i = 0; i < sizeof(payload.bytes); ++i) {
        payload.bytes[i] = (Mini__Byte) i;
    }
    *res = Mini__ResMethods(ResPayload, Mini__I32).MakeOk(payload);
}
