//
// Created by ruipeng on 6/5/19.
//

#include "org_tron_common_zksnark_Librustzcash_LibrustzcashJNI.h"
#include "librustzcash.h"
#include "JniBuffers.h"
#include <cstring>


/*
 * Matt
 */

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashInitZksnarkParams
 * Signature: ([BILjava/lang/String;[BILjava/lang/String;)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashInitZksnarkParams
    (JNIEnv * env, jobject, jstring spend_path, jstring spend_hash, jstring output_path, jstring output_hash) {
    jni::UtfChars spendPath, spendHash, outputPath, outputHash;
    if (!spendPath.read(env, spend_path) || !spendHash.read(env, spend_hash)
        || !outputPath.read(env, output_path) || !outputHash.read(env, output_hash)) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_init_zksnark_params(
        reinterpret_cast<const unsigned char*>(spendPath.data()), std::strlen(spendPath.data()),
        spendHash.data(),
        reinterpret_cast<const unsigned char*>(outputPath.data()), std::strlen(outputPath.data()),
        outputHash.data());
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashZip32XskMaster
 * Signature: ([BI[B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashZip32XskMaster
  (JNIEnv * env, jobject, jbyteArray seed, jint seedlen, jbyteArray xsk_master) {
    jni::Input seedBytes;
    jni::Bytes<169> xsk_masterBytes;
    if (!jni::fits(env, xsk_master, sizeof(xsk_masterBytes.data))
        || !seedBytes.read(env, seed, seedlen)) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_zip32_xsk_master(seedBytes.data(), seedlen, xsk_masterBytes.data);
    xsk_masterBytes.write(env, xsk_master);
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashZip32XskDerive
 * Signature: ([BI[B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashZip32XskDerive
  (JNIEnv * env, jobject, jbyteArray xsk_parent, jint i, jbyteArray xsk_i) {
    jni::Bytes<169> xsk_parentBytes;
    jni::Bytes<169> xsk_iBytes;
    if (!jni::fits(env, xsk_i, sizeof(xsk_iBytes.data))
        || !xsk_parentBytes.read(env, xsk_parent)) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_zip32_xsk_derive(xsk_parentBytes.data, i, xsk_iBytes.data);
    xsk_iBytes.write(env, xsk_i);
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashZip32XfvkAddress
 * Signature: ([B[B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashZip32XfvkAddress
  (JNIEnv * env, jobject, jbyteArray xfvk, jbyteArray j, jbyteArray j_ret, jbyteArray addr_ret) {
    jni::Bytes<169> xfvkBytes;
    jni::Bytes<11> jBytes;
    jni::Bytes<11> j_retBytes;
    jni::Bytes<43> addr_retBytes;
    if (!jni::fits(env, j_ret, sizeof(j_retBytes.data))
        || !jni::fits(env, addr_ret, sizeof(addr_retBytes.data))
        || env->IsSameObject(j_ret, addr_ret)
        || !xfvkBytes.read(env, xfvk)
        || !jBytes.read(env, j)) {
        return JNI_FALSE;
    }
    if (!librustzcash_zip32_xfvk_address(
            xfvkBytes.data, jBytes.data, j_retBytes.data, addr_retBytes.data)) {
        return JNI_FALSE;
    }
    return j_retBytes.write(env, j_ret) &&
           addr_retBytes.write(env, addr_ret) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashAskToAk
 * Signature: ([B[B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashAskToAk
  (JNIEnv * env, jobject, jbyteArray ask, jbyteArray result) {
    jni::Bytes<32> askBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !askBytes.read(env, ask)) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_ask_to_ak(askBytes.data, resultBytes.data);
    resultBytes.write(env, result);
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingComputeNf
 * Signature: ([B[BJ[B[B[BJ[B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingComputeNf
  (JNIEnv * env, jobject, jbyteArray diversifier, jbyteArray pk_d, jlong value, jbyteArray r, jbyteArray ak, jbyteArray nk, jlong position, jbyteArray result) {
    jni::Bytes<11> diversifierBytes;
    jni::Bytes<32> pk_dBytes;
    jni::Bytes<32> rBytes;
    jni::Bytes<32> akBytes;
    jni::Bytes<32> nkBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !diversifierBytes.read(env, diversifier)
        || !pk_dBytes.read(env, pk_d)
        || !rBytes.read(env, r)
        || !akBytes.read(env, ak)
        || !nkBytes.read(env, nk)) {
        jni::invalidBuffer(env);
        return;
    }
    if (!librustzcash_sapling_compute_nf(
            diversifierBytes.data, pk_dBytes.data, value, rBytes.data, akBytes.data,
            nkBytes.data, position, resultBytes.data)) {
        return;
    }
    resultBytes.write(env, result);
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashNskToNk
 * Signature: ([B[B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashNskToNk
  (JNIEnv * env, jobject, jbyteArray nsk, jbyteArray result) {
    jni::Bytes<32> nskBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !nskBytes.read(env, nsk)) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_nsk_to_nk(nskBytes.data, resultBytes.data);
    resultBytes.write(env, result);
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingGenerateR
 * Signature: ([B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingGenerateR
  (JNIEnv * env, jobject, jbyteArray result) {
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_sapling_generate_r(resultBytes.data);
    resultBytes.write(env, result);
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingKaDerivepublic
 * Signature: ([B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingKaDerivepublic
  (JNIEnv * env, jobject, jbyteArray diversifier, jbyteArray esk, jbyteArray result) {
    jni::Bytes<11> diversifierBytes;
    jni::Bytes<32> eskBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !diversifierBytes.read(env, diversifier)
        || !eskBytes.read(env, esk)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_ka_derivepublic(
            diversifierBytes.data, eskBytes.data, resultBytes.data)) {
        return JNI_FALSE;
    }
    return resultBytes.write(env, result) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashCrhIvk
 * Signature: ([B[B[B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashCrhIvk
  (JNIEnv *env, jobject, jbyteArray ak, jbyteArray nk, jbyteArray result) {
    jni::Bytes<32> akBytes;
    jni::Bytes<32> nkBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !akBytes.read(env, ak)
        || !nkBytes.read(env, nk)) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_crh_ivk(akBytes.data, nkBytes.data, resultBytes.data);
    resultBytes.write(env, result);
}

/*
 * Kiven
 */

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingKaAgree
 * Signature: ([B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingKaAgree
  (JNIEnv * env, jobject, jbyteArray p, jbyteArray sk, jbyteArray result) {
    jni::Bytes<32> pBytes;
    jni::Bytes<32> skBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !pBytes.read(env, p)
        || !skBytes.read(env, sk)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_ka_agree(pBytes.data, skBytes.data, resultBytes.data)) {
        return JNI_FALSE;
    }
    return resultBytes.write(env, result) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashCheckDiversifier
 * Signature: ([B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashCheckDiversifier
  (JNIEnv * env, jobject, jbyteArray diversifier) {
    jni::Bytes<11> diversifierBytes;
    if (!diversifierBytes.read(env, diversifier)) {
        return JNI_FALSE;
    }
    if (!librustzcash_check_diversifier(diversifierBytes.data)) {
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashIvkToPkd
 * Signature: ([B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashIvkToPkd
  (JNIEnv * env, jobject, jbyteArray ivk, jbyteArray diversifier, jbyteArray result) {
    jni::Bytes<32> ivkBytes;
    jni::Bytes<11> diversifierBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !ivkBytes.read(env, ivk)
        || !diversifierBytes.read(env, diversifier)) {
        return JNI_FALSE;
    }
    if (!librustzcash_ivk_to_pkd(ivkBytes.data, diversifierBytes.data, resultBytes.data)) {
        return JNI_FALSE;
    }
    return resultBytes.write(env, result) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingComputeCm
 * Signature: ([B[BJ[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingComputeCm
  (JNIEnv * env, jobject, jbyteArray diversifier, jbyteArray pk_d, jlong value, jbyteArray r, jbyteArray result) {
    jni::Bytes<11> diversifierBytes;
    jni::Bytes<32> pk_dBytes;
    jni::Bytes<32> rBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !diversifierBytes.read(env, diversifier)
        || !pk_dBytes.read(env, pk_d)
        || !rBytes.read(env, r)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_compute_cm(
            diversifierBytes.data, pk_dBytes.data, value, rBytes.data,
            resultBytes.data)) {
        return JNI_FALSE;
    }
    return resultBytes.write(env, result) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingProvingCtxInit
 * Signature: ()J
 */
JNIEXPORT jlong JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingProvingCtxInit
  (JNIEnv *, jobject) {
  return reinterpret_cast<jlong>(librustzcash_sapling_proving_ctx_init());
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingSpendProof
 * Signature: (J[B[B[B[B[BJ[B[B[B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingSpendProof
  (JNIEnv * env, jobject, jlong ctx, jbyteArray ak, jbyteArray nsk, jbyteArray diversifier, jbyteArray rcm, jbyteArray ar,
  jlong value, jbyteArray anchor, jbyteArray witness, jbyteArray cv, jbyteArray rk, jbyteArray zkproof) {
    jni::Bytes<32> akBytes;
    jni::Bytes<32> nskBytes;
    jni::Bytes<11> diversifierBytes;
    jni::Bytes<32> rcmBytes;
    jni::Bytes<32> arBytes;
    jni::Bytes<32> anchorBytes;
    jni::Bytes<1065> witnessBytes;
    jni::Bytes<32> cvBytes;
    jni::Bytes<32> rkBytes;
    jni::Bytes<192> zkproofBytes;
    if (ctx == 0
        || !jni::fits(env, cv, sizeof(cvBytes.data))
        || !jni::fits(env, rk, sizeof(rkBytes.data))
        || !jni::fits(env, zkproof, sizeof(zkproofBytes.data))
        || env->IsSameObject(cv, rk)
        || env->IsSameObject(cv, zkproof)
        || env->IsSameObject(rk, zkproof)
        || !akBytes.read(env, ak)
        || !nskBytes.read(env, nsk)
        || !diversifierBytes.read(env, diversifier)
        || !rcmBytes.read(env, rcm)
        || !arBytes.read(env, ar)
        || !anchorBytes.read(env, anchor)
        || !witnessBytes.read(env, witness)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_spend_proof(
            reinterpret_cast<void*>(ctx), akBytes.data, nskBytes.data,
            diversifierBytes.data, rcmBytes.data, arBytes.data, value,
            anchorBytes.data, witnessBytes.data, cvBytes.data, rkBytes.data,
            zkproofBytes.data)) {
        return JNI_FALSE;
    }
    return cvBytes.write(env, cv) &&
           rkBytes.write(env, rk) &&
           zkproofBytes.write(env, zkproof) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingOutputProof
 * Signature: (J[B[B[B[BJ[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingOutputProof
  (JNIEnv * env, jobject, jlong ctx, jbyteArray esk, jbyteArray diversifier, jbyteArray pk_d, jbyteArray rcm, jlong value, jbyteArray cv, jbyteArray zkproof) {
    jni::Bytes<32> eskBytes;
    jni::Bytes<11> diversifierBytes;
    jni::Bytes<32> pk_dBytes;
    jni::Bytes<32> rcmBytes;
    jni::Bytes<32> cvBytes;
    jni::Bytes<192> zkproofBytes;
    if (ctx == 0
        || !jni::fits(env, cv, sizeof(cvBytes.data))
        || !jni::fits(env, zkproof, sizeof(zkproofBytes.data))
        || env->IsSameObject(cv, zkproof)
        || !eskBytes.read(env, esk)
        || !diversifierBytes.read(env, diversifier)
        || !pk_dBytes.read(env, pk_d)
        || !rcmBytes.read(env, rcm)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_output_proof(
            reinterpret_cast<void*>(ctx), eskBytes.data, diversifierBytes.data,
            pk_dBytes.data, rcmBytes.data, value, cvBytes.data, zkproofBytes.data)) {
        return JNI_FALSE;
    }
    return cvBytes.write(env, cv) &&
           zkproofBytes.write(env, zkproof) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingSpendSig
 * Signature: ([B[B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingSpendSig
  (JNIEnv * env, jobject, jbyteArray ask, jbyteArray ar, jbyteArray sighash, jbyteArray result) {
    jni::Bytes<32> askBytes;
    jni::Bytes<32> arBytes;
    jni::Bytes<32> sighashBytes;
    jni::Bytes<64> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !askBytes.read(env, ask)
        || !arBytes.read(env, ar)
        || !sighashBytes.read(env, sighash)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_spend_sig(
            askBytes.data, arBytes.data, sighashBytes.data, resultBytes.data)) {
        return JNI_FALSE;
    }
    return resultBytes.write(env, result) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingBindingSig
 * Signature: (JJ[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingBindingSig
  (JNIEnv * env, jobject, jlong ctx, jlong valueBalance, jbyteArray sighash, jbyteArray result) {
    jni::Bytes<32> sighashBytes;
    jni::Bytes<64> resultBytes;
    if (ctx == 0
        || !jni::fits(env, result, sizeof(resultBytes.data))
        || !sighashBytes.read(env, sighash)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_binding_sig(
            reinterpret_cast<void*>(ctx), valueBalance, sighashBytes.data,
            resultBytes.data)) {
        return JNI_FALSE;
    }
    return resultBytes.write(env, result) ? JNI_TRUE : JNI_FALSE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingProvingCtxFree
 * Signature: (J)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingProvingCtxFree
  (JNIEnv *, jobject, jlong ctx) {
  if (ctx == 0) {
    return;
  }
  librustzcash_sapling_proving_ctx_free(reinterpret_cast<void*>(ctx));
}

/*
 * Olenheim
 */

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingVerificationCtxInit
 * Signature: ()J
 */
JNIEXPORT jlong JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingVerificationCtxInit
  (JNIEnv *, jobject) {
    return reinterpret_cast<jlong>(librustzcash_sapling_verification_ctx_init());
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingCheckSpend
 * Signature: (J[B[B[B[B[B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingCheckSpend
  (JNIEnv * env, jobject, jlong ctx, jbyteArray cv, jbyteArray anchor, jbyteArray nullifier, jbyteArray rk, jbyteArray zkproof, jbyteArray spendAuthSig, jbyteArray sighashValue) {
    jni::Bytes<32> cvBytes;
    jni::Bytes<32> anchorBytes;
    jni::Bytes<32> nullifierBytes;
    jni::Bytes<32> rkBytes;
    jni::Bytes<192> zkproofBytes;
    jni::Bytes<64> spendAuthSigBytes;
    jni::Bytes<32> sighashValueBytes;
    if (ctx == 0
        || !cvBytes.read(env, cv)
        || !anchorBytes.read(env, anchor)
        || !nullifierBytes.read(env, nullifier)
        || !rkBytes.read(env, rk)
        || !zkproofBytes.read(env, zkproof)
        || !spendAuthSigBytes.read(env, spendAuthSig)
        || !sighashValueBytes.read(env, sighashValue)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_check_spend(
            reinterpret_cast<void*>(ctx), cvBytes.data, anchorBytes.data,
            nullifierBytes.data, rkBytes.data, zkproofBytes.data,
            spendAuthSigBytes.data, sighashValueBytes.data)) {
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingCheckOutput
 * Signature: (J[B[B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingCheckOutput
  (JNIEnv *env, jobject, jlong ctx, jbyteArray cv, jbyteArray cm, jbyteArray ephemeralKey, jbyteArray zkproof) {
    jni::Bytes<32> cvBytes;
    jni::Bytes<32> cmBytes;
    jni::Bytes<32> ephemeralKeyBytes;
    jni::Bytes<192> zkproofBytes;
    if (ctx == 0
        || !cvBytes.read(env, cv)
        || !cmBytes.read(env, cm)
        || !ephemeralKeyBytes.read(env, ephemeralKey)
        || !zkproofBytes.read(env, zkproof)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_check_output(
            reinterpret_cast<void*>(ctx), cvBytes.data, cmBytes.data,
            ephemeralKeyBytes.data, zkproofBytes.data)) {
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingFinalCheck
 * Signature: (JJ[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingFinalCheck
  (JNIEnv * env, jobject, jlong ctx, jlong valueBalance, jbyteArray bindingSig, jbyteArray sighashValue) {
    jni::Bytes<64> bindingSigBytes;
    jni::Bytes<32> sighashValueBytes;
    if (ctx == 0
        || !bindingSigBytes.read(env, bindingSig)
        || !sighashValueBytes.read(env, sighashValue)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_final_check(
            reinterpret_cast<void*>(ctx), valueBalance, bindingSigBytes.data,
            sighashValueBytes.data)) {
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingCheckSpendNew
 * Signature: ([B[B[B[B[B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingCheckSpendNew
  (JNIEnv * env, jobject, jbyteArray cv, jbyteArray anchor, jbyteArray nullifier, jbyteArray rk, jbyteArray zkproof, jbyteArray spendAuthSig, jbyteArray sighashValue) {
    jni::Bytes<32> cvBytes;
    jni::Bytes<32> anchorBytes;
    jni::Bytes<32> nullifierBytes;
    jni::Bytes<32> rkBytes;
    jni::Bytes<192> zkproofBytes;
    jni::Bytes<64> spendAuthSigBytes;
    jni::Bytes<32> sighashValueBytes;
    if (!cvBytes.read(env, cv)
        || !anchorBytes.read(env, anchor)
        || !nullifierBytes.read(env, nullifier)
        || !rkBytes.read(env, rk)
        || !zkproofBytes.read(env, zkproof)
        || !spendAuthSigBytes.read(env, spendAuthSig)
        || !sighashValueBytes.read(env, sighashValue)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_check_spend_new(
            cvBytes.data, anchorBytes.data, nullifierBytes.data, rkBytes.data,
            zkproofBytes.data, spendAuthSigBytes.data, sighashValueBytes.data)) {
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingCheckOutputNew
 * Signature: ([B[B[B[B)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingCheckOutputNew
  (JNIEnv *env, jobject, jbyteArray cv, jbyteArray cm, jbyteArray ephemeralKey, jbyteArray zkproof) {
    jni::Bytes<32> cvBytes;
    jni::Bytes<32> cmBytes;
    jni::Bytes<32> ephemeralKeyBytes;
    jni::Bytes<192> zkproofBytes;
    if (!cvBytes.read(env, cv)
        || !cmBytes.read(env, cm)
        || !ephemeralKeyBytes.read(env, ephemeralKey)
        || !zkproofBytes.read(env, zkproof)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_check_output_new(
            cvBytes.data, cmBytes.data, ephemeralKeyBytes.data, zkproofBytes.data)) {
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingFinalCheckNew
 * Signature: (J[B[B[BI[BI)Z
 */
JNIEXPORT jboolean JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingFinalCheckNew
  (JNIEnv * env, jobject, jlong valueBalance, jbyteArray bindingSig, jbyteArray sighashValue, jbyteArray spendCv, jint spendCvLen, jbyteArray outputCv, jint outputCvLen) {
    jni::Bytes<64> bindingSigBytes;
    jni::Bytes<32> sighashValueBytes;
    jni::Input spendCvBytes;
    jni::Input outputCvBytes;
    if (spendCvLen <= 0 || spendCvLen % 32 != 0
        || outputCvLen <= 0 || outputCvLen % 32 != 0
        || !bindingSigBytes.read(env, bindingSig)
        || !sighashValueBytes.read(env, sighashValue)
        || !spendCvBytes.read(env, spendCv, spendCvLen)
        || !outputCvBytes.read(env, outputCv, outputCvLen)) {
        return JNI_FALSE;
    }
    if (!librustzcash_sapling_final_check_new(
            valueBalance, bindingSigBytes.data, sighashValueBytes.data,
            spendCvBytes.data(), spendCvLen, outputCvBytes.data(), outputCvLen)) {
        return JNI_FALSE;
    }
    return JNI_TRUE;
}


/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashSaplingVerificationCtxFree
 * Signature: (J)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashSaplingVerificationCtxFree
  (JNIEnv *, jobject, jlong ctx) {
//    void librustzcash_sapling_verification_ctx_free(void *);
    if (ctx == 0) {
      return;
    }
    librustzcash_sapling_verification_ctx_free(reinterpret_cast<void*>(ctx));
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashMerkleHash
 * Signature: (I[B[B[B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashMerkleHash
  (JNIEnv *env, jobject, jint depth, jbyteArray a, jbyteArray b, jbyteArray result) {
    jni::Bytes<32> aBytes;
    jni::Bytes<32> bBytes;
    jni::Bytes<32> resultBytes;
    if (depth < 0 || depth > 62
        || !jni::fits(env, result, sizeof(resultBytes.data))
        || !aBytes.read(env, a)
        || !bBytes.read(env, b)) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_merkle_hash(depth, aBytes.data, bBytes.data, resultBytes.data);
    resultBytes.write(env, result);
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashTreeUncommitted
 * Signature: ([B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashTreeUncommitted
  (JNIEnv *env, jobject, jbyteArray result) {
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_tree_uncommitted(resultBytes.data);
    resultBytes.write(env, result);
}

/*
 * Class:     org_tron_common_zksnark_Librustzcash_LibrustzcashJNI
 * Method:    librustzcashToScalar
 * Signature: ([B[B)V
 */
JNIEXPORT void JNICALL Java_org_tron_common_zksnark_Librustzcash_00024LibrustzcashJNI_librustzcashToScalar
  (JNIEnv *env, jobject, jbyteArray input, jbyteArray result) {
    jni::Bytes<64> inputBytes;
    jni::Bytes<32> resultBytes;
    if (!jni::fits(env, result, sizeof(resultBytes.data))
        || !inputBytes.read(env, input)) {
        jni::invalidBuffer(env);
        return;
    }
    librustzcash_to_scalar(inputBytes.data, resultBytes.data);
    resultBytes.write(env, result);
}
