//
// Created by ruipeng on 6/5/19.
//

#include "org_tron_common_zksnark_Libsodium_LibsodiumJNI.h"
#include "sodium.h"
#include "JniBuffers.h"
#include <memory>
#include <new>

JNIEXPORT jlong JNICALL Java_org_tron_common_zksnark_Libsodium_00024LibsodiumJNI_crypto_1generichash_1blake2b_1state_1init
    (JNIEnv *, jobject) {
    crypto_generichash_blake2b_state* state_p = new (std::nothrow) crypto_generichash_blake2b_state();
    if (!state_p) {
        return 0;
    }

    return reinterpret_cast<jlong>(state_p);
}

JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Libsodium_00024LibsodiumJNI_crypto_1generichash_1blake2b_1state_1free
(JNIEnv *, jobject, jlong state) {
    auto* state_p = reinterpret_cast<crypto_generichash_blake2b_state*>(state);
    if (state_p) {
        delete state_p;
    }
}

namespace {

bool validHashSize(jint size) {
    return size > 0 && size <= crypto_generichash_blake2b_BYTES_MAX;
}

struct HashParameters {
    jni::Input key;
    jni::Bytes<crypto_generichash_blake2b_SALTBYTES> salt;
    jni::Bytes<crypto_generichash_blake2b_PERSONALBYTES> personal;

    bool read(JNIEnv* env, jbyteArray keyArray, jint keyLength, jbyteArray saltArray,
              jbyteArray personalArray) {
        return keyLength <= crypto_generichash_blake2b_KEYBYTES_MAX
            && key.read(env, keyArray, keyLength, true)
            && (!saltArray || salt.read(env, saltArray))
            && (!personalArray || personal.read(env, personalArray));
    }
};

struct AeadInputs {
    jni::Input message;
    jni::Input associated;
    jni::Bytes<crypto_aead_chacha20poly1305_ietf_NPUBBYTES> nonce;
    jni::Bytes<crypto_aead_chacha20poly1305_ietf_KEYBYTES> key;

    bool read(JNIEnv* env, jbyteArray data, jlong length, jbyteArray ad, jlong adlen,
              jbyteArray npub, jbyteArray k) {
        return nonce.read(env, npub) && key.read(env, k)
            && message.read(env, data, length, true) && associated.read(env, ad, adlen, true);
    }
};

// Only publish authenticated plaintext and the corresponding length on success.
class AeadOutput {
public:
    explicit AeadOutput(jsize size)
        : size(size), bytes(new (std::nothrow) unsigned char[size ? size : 1]) {}
    ~AeadOutput() {
        if (bytes) sodium_memzero(bytes.get(), size);
    }
    unsigned char* data() { return bytes.get(); }
    jint publish(JNIEnv* env, jbyteArray output, jlongArray length) const {
        if (output && size) {
            env->SetByteArrayRegion(output, 0, size, reinterpret_cast<const jbyte*>(bytes.get()));
            if (env->ExceptionCheck()) return -1;
        }
        if (length) {
            const jlong written = size;
            env->SetLongArrayRegion(length, 0, 1, &written);
        }
        return env->ExceptionCheck() ? -1 : 0;
    }
private:
    jsize size;
    std::unique_ptr<unsigned char[]> bytes;
};

} // namespace

JNIEXPORT jint JNICALL Java_org_tron_common_zksnark_Libsodium_00024LibsodiumJNI_crypto_1generichash_1blake2b_1init_1salt_1personal
    (JNIEnv *env, jobject, jlong state, jbyteArray key, jint keylen, jint outlen, jbyteArray salt, jbyteArray personal) {
    auto* hash = reinterpret_cast<crypto_generichash_blake2b_state*>(state);
    HashParameters params;
    if (!hash || !validHashSize(outlen) || !params.read(env, key, keylen, salt, personal)) {
        return -1;
    }
    return crypto_generichash_blake2b_init_salt_personal(hash, keylen ? params.key.data() : nullptr,
            keylen, outlen, params.salt.data, params.personal.data);
}

JNIEXPORT jint JNICALL Java_org_tron_common_zksnark_Libsodium_00024LibsodiumJNI_crypto_1generichash_1blake2b_1update
    (JNIEnv *env, jobject, jlong state, jbyteArray in, jlong inlen) {
    auto* hash = reinterpret_cast<crypto_generichash_blake2b_state*>(state);
    jni::Input input;
    if (!hash || !input.read(env, in, inlen, true)) return -1;
    return crypto_generichash_blake2b_update(hash, input.data(), inlen);
}

JNIEXPORT jint JNICALL Java_org_tron_common_zksnark_Libsodium_00024LibsodiumJNI_crypto_1generichash_1blake2b_1final
    (JNIEnv *env, jobject, jlong state, jbyteArray out, jint outlen) {
    auto* hash = reinterpret_cast<crypto_generichash_blake2b_state*>(state);
    if (!hash || !validHashSize(outlen) || !jni::fits(env, out, outlen)) return -1;
    jni::Bytes<crypto_generichash_blake2b_BYTES_MAX> digest;
    int status = crypto_generichash_blake2b_final(hash, digest.data, outlen);
    if (status != 0) return status;
    env->SetByteArrayRegion(out, 0, outlen, reinterpret_cast<const jbyte*>(digest.data));
    return env->ExceptionCheck() ? -1 : 0;
}

JNIEXPORT jint JNICALL Java_org_tron_common_zksnark_Libsodium_00024LibsodiumJNI_crypto_1generichash_1blake2b_1salt_1personal
    (JNIEnv *env, jobject, jbyteArray out, jint outlen, jbyteArray in, jlong inlen, jbyteArray key, jint keylen, jbyteArray salt, jbyteArray personal) {
    HashParameters params;
    jni::Input input;
    if (!validHashSize(outlen) || !jni::fits(env, out, outlen)
        || !params.read(env, key, keylen, salt, personal) || !input.read(env, in, inlen, true)) {
        return -1;
    }
    jni::Bytes<crypto_generichash_blake2b_BYTES_MAX> digest;
    int status = crypto_generichash_blake2b_salt_personal(digest.data, outlen, input.data(), inlen,
            keylen ? params.key.data() : nullptr, keylen, params.salt.data, params.personal.data);
    if (status != 0) return status;
    env->SetByteArrayRegion(out, 0, outlen, reinterpret_cast<const jbyte*>(digest.data));
    return env->ExceptionCheck() ? -1 : 0;
}

JNIEXPORT jint JNICALL Java_org_tron_common_zksnark_Libsodium_00024LibsodiumJNI_crypto_1aead_1chacha20poly1305_1ietf_1decrypt
    (JNIEnv *env, jobject, jbyteArray m, jlongArray mlen_p, jbyteArray /* nsec */, jbyteArray c, jlong clen, jbyteArray ad, jlong adlen, jbyteArray npub, jbyteArray k) {
    const jlong tagSize = crypto_aead_chacha20poly1305_ietf_ABYTES;
    AeadInputs inputs;
    if (clen < tagSize || !jni::fits(env, c, clen) || (m && !jni::fits(env, m, clen - tagSize))
        || (mlen_p && !jni::fits(env, mlen_p, 1))
        || !inputs.read(env, c, clen, ad, adlen, npub, k)) return -1;

    const jsize size = static_cast<jsize>(clen - tagSize);
    if (!m) {
        int status = crypto_aead_chacha20poly1305_ietf_decrypt(nullptr, nullptr, nullptr,
                inputs.message.data(), clen, inputs.associated.data(), adlen,
                inputs.nonce.data, inputs.key.data);
        if (status == 0 && mlen_p) {
            const jlong written = size;
            env->SetLongArrayRegion(mlen_p, 0, 1, &written);
        }
        return env->ExceptionCheck() ? -1 : status;
    }
    AeadOutput plaintext(size);
    if (!plaintext.data()) return -1;
    int status = crypto_aead_chacha20poly1305_ietf_decrypt(plaintext.data(), nullptr, nullptr,
            inputs.message.data(), clen, inputs.associated.data(), adlen,
            inputs.nonce.data, inputs.key.data);
    return status == 0 ? plaintext.publish(env, m, mlen_p) : status;
}

JNIEXPORT jint JNICALL Java_org_tron_common_zksnark_Libsodium_00024LibsodiumJNI_crypto_1aead_1chacha20poly1305_1ietf_1encrypt
    (JNIEnv *env, jobject, jbyteArray c, jlongArray clen_p, jbyteArray m, jlong mlen, jbyteArray ad, jlong adlen, jbyteArray /* nsec */, jbyteArray npub, jbyteArray k) {
    const jlong tagSize = crypto_aead_chacha20poly1305_ietf_ABYTES;
    AeadInputs inputs;
    if (!inputs.read(env, m, mlen, ad, adlen, npub, k) || !jni::fits(env, c, mlen + tagSize)
        || (clen_p && !jni::fits(env, clen_p, 1))) return -1;

    AeadOutput ciphertext(static_cast<jsize>(mlen + tagSize));
    if (!ciphertext.data()) return -1;
    int status = crypto_aead_chacha20poly1305_ietf_encrypt(ciphertext.data(), nullptr,
            inputs.message.data(), mlen, inputs.associated.data(), adlen, nullptr,
            inputs.nonce.data, inputs.key.data);
    return status == 0 ? ciphertext.publish(env, c, clen_p) : status;
}
