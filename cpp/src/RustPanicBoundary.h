#ifndef ZKSNARK_RUST_PANIC_BOUNDARY_H
#define ZKSNARK_RUST_PANIC_BOUNDARY_H

#include <jni.h>
#include "librustzcash.h"

// Declared first in each JNI method: runs after local leases are released and
// after explicit ReleaseByteArrayElements calls, including early returns.
class RustPanicBoundary {
public:
    explicit RustPanicBoundary(JNIEnv* env) : env_(env), failed_(false) {
        librustzcash_take_last_error(); // Discard status from an earlier native call.
    }

    ~RustPanicBoundary() noexcept {
        const uint32_t error = librustzcash_take_last_error();
        if ((error == 0 && !failed_) || env_->ExceptionCheck()) return;
        const char* type = error == LIBRUSTZCASH_FFI_INVALID_ARGUMENT
            ? "java/lang/IllegalArgumentException" : "java/lang/IllegalStateException";
        jclass exception = env_->FindClass(type);
        if (exception != nullptr) {
            env_->ThrowNew(exception, error == LIBRUSTZCASH_FFI_INVALID_ARGUMENT
                ? "Invalid Rust FFI argument" : error == LIBRUSTZCASH_FFI_PANIC
                    ? "Rust native operation panicked; operation failed"
                    : error == LIBRUSTZCASH_FFI_RESOURCE_CONFIG
                        ? "Invalid Sapling proving resource configuration" : "Rust native operation failed");
            env_->DeleteLocalRef(exception);
        }
    }

    RustPanicBoundary(const RustPanicBoundary&) = delete;
    RustPanicBoundary& operator=(const RustPanicBoundary&) = delete;

    void check(bool succeeded) noexcept { if (!succeeded) failed_ = true; }

private:
    JNIEnv* env_;
    bool failed_;
};

#endif
