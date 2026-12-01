#ifndef ZKSNARK_PARAMETER_INIT_H
#define ZKSNARK_PARAMETER_INIT_H

#include <cstddef>
#include <jni.h>
#include "librustzcash.h"

namespace sapling_init {

inline void throwError(JNIEnv* env, const char* type, const char* message) {
    if (env->ExceptionCheck()) return;
    jclass error = env->FindClass(type);
    if (error != nullptr) {
        env->ThrowNew(error, message);
        env->DeleteLocalRef(error);
    }
}

// Retain the JNI string lease until the checked Rust call has returned.
class HashString {
    JNIEnv* env_;
    jstring value_;
    const char* data_;
public:
    HashString(JNIEnv* env, jstring value)
        : env_(env), value_(value), data_(env->GetStringUTFChars(value, nullptr)) {}
    ~HashString() {
        if (data_ != nullptr) env_->ReleaseStringUTFChars(value_, data_);
    }
    const char* data() const { return data_; }
    HashString(const HashString&) = delete;
    HashString& operator=(const HashString&) = delete;
};

class PathString {
    JNIEnv* env_;
    jstring value_;
    const jchar* units_ = nullptr;
    jbyteArray utf8_ = nullptr;
    jbyte* bytes_ = nullptr;
    size_t length_ = 0;
public:
    PathString(JNIEnv* env, jstring value) : env_(env), value_(value) {}
    ~PathString() {
        if (bytes_ != nullptr) env_->ReleaseByteArrayElements(utf8_, bytes_, JNI_ABORT);
        if (utf8_ != nullptr) env_->DeleteLocalRef(utf8_);
        if (units_ != nullptr) env_->ReleaseStringChars(value_, units_);
    }
    bool read() {
        const jsize length = env_->GetStringLength(value_);
        if (env_->ExceptionCheck()) return false;
        units_ = env_->GetStringChars(value_, nullptr);
        if (units_ == nullptr) return false;
        // Reject NULs and unmatched surrogates rather than silently replacing
        // them when converting Java UTF-16 into a filesystem path.
        bool valid = length > 0;
        for (jsize i = 0; valid && i < length; ++i) {
            const jchar unit = units_[i];
            if (unit == 0) valid = false;
            else if (unit >= 0xd800 && unit <= 0xdbff) {
                if (i + 1 >= length || units_[i + 1] < 0xdc00 || units_[i + 1] > 0xdfff) {
                    valid = false;
                } else ++i;
            } else if (unit >= 0xdc00 && unit <= 0xdfff) valid = false;
        }
        if (!valid) {
            throwError(env_, "java/lang/IllegalArgumentException", "Invalid Sapling parameter path");
            return false;
        }
#ifdef WIN32
        length_ = static_cast<size_t>(length);
#else
        // GetStringUTFChars uses modified UTF-8, which is not filesystem UTF-8
        // for supplementary characters. Ask Java for actual UTF-8 bytes.
        jclass stringClass = env_->FindClass("java/lang/String");
        if (stringClass == nullptr) return false;
        jmethodID getBytes = env_->GetMethodID(stringClass, "getBytes", "(Ljava/lang/String;)[B");
        env_->DeleteLocalRef(stringClass);
        if (getBytes == nullptr) return false;
        jstring charset = env_->NewStringUTF("UTF-8");
        if (charset == nullptr) return false;
        utf8_ = static_cast<jbyteArray>(env_->CallObjectMethod(value_, getBytes, charset));
        const bool conversionFailed = env_->ExceptionCheck();
        env_->DeleteLocalRef(charset);
        if (conversionFailed || utf8_ == nullptr) return false;
        length_ = static_cast<size_t>(env_->GetArrayLength(utf8_));
        bytes_ = env_->GetByteArrayElements(utf8_, nullptr);
        if (bytes_ == nullptr) return false;
#endif
        return true;
    }
    const codeunit* data() const {
#ifdef WIN32
        return reinterpret_cast<const codeunit*>(units_);
#else
        return reinterpret_cast<const codeunit*>(bytes_);
#endif
    }
    size_t size() const { return length_; }
    PathString(const PathString&) = delete;
    PathString& operator=(const PathString&) = delete;
};

inline void throwStatus(JNIEnv* env, uint32_t status) {
    const char* message;
    switch (status) {
        case LIBRUSTZCASH_INIT_OK: return;
        case LIBRUSTZCASH_INIT_INVALID_ARGUMENT:
            throwError(env, "java/lang/IllegalArgumentException", "Invalid Sapling initialization arguments (code 1)");
            return;
        case LIBRUSTZCASH_INIT_IO_ERROR: message = "Cannot read Sapling parameter file (code 2)"; break;
        case LIBRUSTZCASH_INIT_TOO_LARGE: message = "Sapling parameter file exceeds 64 MiB (code 3)"; break;
        case LIBRUSTZCASH_INIT_HASH_MISMATCH: message = "Sapling parameter hash mismatch (code 4)"; break;
        case LIBRUSTZCASH_INIT_INVALID_PARAMETERS: message = "Cannot parse Sapling parameters (code 5)"; break;
        case LIBRUSTZCASH_INIT_ALREADY_INITIALIZED: message = "Sapling already initialized with different parameters (code 6)"; break;
        case LIBRUSTZCASH_INIT_UNAVAILABLE: message = "Sapling parameter storage unavailable (code 7)"; break;
        case LIBRUSTZCASH_INIT_PANIC: message = "Rust parameter initialization panicked (code 8)"; break;
        default: message = "Unknown Sapling parameter initialization error"; break;
    }
    throwError(env, "java/lang/IllegalStateException", message);
}

} // namespace sapling_init
#endif
