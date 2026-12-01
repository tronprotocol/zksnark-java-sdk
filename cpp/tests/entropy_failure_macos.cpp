// Test-only getentropy interposition for the release JNI library on macOS.
// Load before the JVM via DYLD_INSERT_LIBRARIES. Never link into zksnarkjni.
#include "org_tron_common_zksnark_NativeRandomnessTest.h"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <sys/random.h>

static thread_local int fail_after = -1;
static thread_local int failure_calls = 0;

static int failing_getentropy(void *buffer, size_t length) {
    if (fail_after >= 0) {
        ++failure_calls;
        std::memset(buffer, 0xa5, std::min(length, static_cast<size_t>(fail_after)));
        errno = EIO;
        return -1;
    }
    // dyld does not interpose calls originating in the replacement image.
    return getentropy(buffer, length);
}

__attribute__((used)) static const struct {
    const void *replacement;
    const void *original;
} entropy_interposer __attribute__((section("__DATA,__interpose"))) = {
    reinterpret_cast<const void *>(failing_getentropy),
    reinterpret_cast<const void *>(getentropy)
};

JNIEXPORT void JNICALL Java_org_tron_common_zksnark_NativeRandomnessTest_setEntropyFailure(
    JNIEnv *, jclass, jint written) {
    fail_after = written;
    failure_calls = 0;
}

JNIEXPORT jint JNICALL Java_org_tron_common_zksnark_NativeRandomnessTest_entropyFailureCalls(
    JNIEnv *, jclass) {
    return failure_calls;
}
