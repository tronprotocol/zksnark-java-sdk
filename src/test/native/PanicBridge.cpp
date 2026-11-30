#include <jni.h>
#include <stdint.h>
// Compile only into the instrumented test JNI, never the packaged library.
extern "C" void librustzcash_test_inject_panic(uint32_t point);
extern "C" JNIEXPORT void JNICALL
Java_org_tron_common_zksnark_NativePanicBoundaryTest_inject(JNIEnv*, jclass, jint point) {
    librustzcash_test_inject_panic(static_cast<uint32_t>(point));
}

extern "C" void* librustzcash_test_reserve_proof(bool output);
extern "C" void librustzcash_test_release_proof(void* worker);
extern "C" JNIEXPORT jlong JNICALL
Java_org_tron_common_zksnark_NativeProvingResourcesTest_reserve(JNIEnv*, jclass, jboolean output) {
    return reinterpret_cast<jlong>(librustzcash_test_reserve_proof(output == JNI_TRUE));
}
extern "C" JNIEXPORT void JNICALL
Java_org_tron_common_zksnark_NativeProvingResourcesTest_release(JNIEnv*, jclass, jlong worker) {
    librustzcash_test_release_proof(reinterpret_cast<void*>(worker));
}
