#include <jni.h>
#include <stdint.h>
// Compile only into the instrumented test JNI, never the packaged library.
extern "C" void librustzcash_test_inject_panic(uint32_t point);
extern "C" JNIEXPORT void JNICALL
Java_org_tron_common_zksnark_NativePanicBoundaryTest_inject(JNIEnv*, jclass, jint point) {
    librustzcash_test_inject_panic(static_cast<uint32_t>(point));
}
