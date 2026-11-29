#ifndef ZKSNARK_JNI_BUFFERS_H
#define ZKSNARK_JNI_BUFFERS_H

#include <jni.h>
#include <sodium.h>

namespace jni {

inline bool fits(JNIEnv* env, jarray array, jlong length) {
    return array != nullptr && length >= 0 && length <= env->GetArrayLength(array);
}

inline void invalidBuffer(JNIEnv* env) {
    if (!env->ExceptionCheck()) {
        jclass type = env->FindClass("java/lang/IllegalArgumentException");
        if (type != nullptr) env->ThrowNew(type, "Invalid native buffer or length");
    }
}

class UtfChars {
public:
    UtfChars() = default;
    UtfChars(const UtfChars&) = delete;
    UtfChars& operator=(const UtfChars&) = delete;
    ~UtfChars() {
        if (bytes) env->ReleaseStringUTFChars(string, bytes);
    }
    bool read(JNIEnv* e, jstring value) {
        if (!value) return false;
        env = e;
        string = value;
        bytes = env->GetStringUTFChars(value, nullptr);
        return bytes != nullptr;
    }
    const char* data() const { return bytes; }
private:
    JNIEnv* env = nullptr;
    jstring string = nullptr;
    const char* bytes = nullptr;
};

// Operate only on the prefix specified by the C ABI, including for in-place calls.
template<size_t N>
struct Bytes {
    unsigned char data[N] = {};
    ~Bytes() { sodium_memzero(data, N); }

    bool read(JNIEnv* env, jbyteArray array) {
        if (!fits(env, array, N)) return false;
        env->GetByteArrayRegion(array, 0, N, reinterpret_cast<jbyte*>(data));
        return !env->ExceptionCheck();
    }

    bool write(JNIEnv* env, jbyteArray array) const {
        env->SetByteArrayRegion(array, 0, N, reinterpret_cast<const jbyte*>(data));
        return !env->ExceptionCheck();
    }
};

// A read-only lease for variable-length inputs. Optional empty inputs have a
// non-null address so downstream implementations can safely form an empty slice.
class Input {
public:
    Input() = default;
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;
    ~Input() {
        if (bytes) env->ReleaseByteArrayElements(array, bytes, JNI_ABORT);
    }
    bool read(JNIEnv* e, jbyteArray a, jlong length, bool optional = false) {
        if (!a) return optional && length == 0;
        if (!fits(e, a, length)) return false;
        if (length == 0) return true;
        env = e;
        array = a;
        bytes = e->GetByteArrayElements(a, nullptr);
        return bytes != nullptr;
    }
    const unsigned char* data() const {
        return bytes ? reinterpret_cast<const unsigned char*>(bytes) : &empty;
    }
private:
    JNIEnv* env = nullptr;
    jbyteArray array = nullptr;
    jbyte* bytes = nullptr;
    unsigned char empty = 0;
};

} // namespace jni
#endif
