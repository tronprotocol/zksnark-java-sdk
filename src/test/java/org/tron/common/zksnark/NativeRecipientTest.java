package org.tron.common.zksnark;

import java.util.Arrays;
import org.junit.Assert;
import org.junit.Assume;
import org.junit.BeforeClass;
import org.junit.Test;

/** Run with -Drecipient.test.library=/absolute/path/to/rebuilt/release/JNI. */
public class NativeRecipientTest {
  private static Librustzcash library;
  private static final byte[] D = {
      0x4c, 0x41, (byte) 0x8c, (byte) 0xf6, 0x5a, 0x72,
      0x10, (byte) 0xd9, (byte) 0xb6, 0x65, (byte) 0x88};

  @BeforeClass
  public static void initialize() throws Exception {
    String path = System.getProperty("recipient.test.library");
    Assume.assumeNotNull(path);
    System.load(path);
    library = new Librustzcash();
    NativePanicBoundaryTest.initialize(library);
  }

  private static byte[] scalar(int value) {
    byte[] result = new byte[32];
    result[0] = (byte) value;
    return result;
  }

  private static byte[] filled(int size) {
    byte[] result = new byte[size];
    Arrays.fill(result, (byte) 9);
    return result;
  }

  private static byte[] publicKey(int secret) {
    byte[] result = new byte[32];
    Assert.assertTrue(library.librustzcashSaplingKaDerivepublic(D, scalar(secret), result));
    return result;
  }

  @Test
  public void outputRejectsDegenerateRecipientsAndAllowsSameContextRetry() {
    byte[] recipient = publicKey(1);
    byte[] epk = publicKey(4);
    byte[] cm = new byte[32];
    Assert.assertTrue(library.librustzcashSaplingComputeCm(D, recipient, 7, scalar(6), cm));
    long proving = library.librustzcashSaplingProvingCtxInit();
    long verifying = library.librustzcashSaplingVerificationCtxInit();
    try {
      // Start with nonempty contexts, so clearing state on rejection also fails the test.
      for (int iteration = 0; iteration < 2; iteration++) {
        byte[] cv = new byte[32], proof = new byte[192];
        Assert.assertTrue(library.librustzcashSaplingOutputProof(
            proving, scalar(4), D, recipient, scalar(6), 7, cv, proof));
        Assert.assertTrue(library.librustzcashSaplingCheckOutput(verifying, cv, cm, epk, proof));
        for (int y : new int[] {1, 0}) {
          for (int sign : new int[] {0, 128}) {
            byte[] point = scalar(y);
            point[31] = (byte) sign;
            rejected(proving, scalar(4), point);
          }
        }
        rejected(proving, scalar(0), recipient);
        byte[] malformed = new byte[32];
        Arrays.fill(malformed, (byte) 0xff);
        rejected(proving, scalar(4), malformed);
      }
      byte[] binding = new byte[64], sighash = new byte[32];
      Assert.assertTrue(library.librustzcashSaplingBindingSig(proving, -14, sighash, binding));
      Assert.assertTrue(library.librustzcashSaplingFinalCheck(verifying, -14, binding, sighash));
    } finally {
      library.librustzcashSaplingProvingCtxFree(proving);
      library.librustzcashSaplingVerificationCtxFree(verifying);
    }
  }

  private static void rejected(long context, byte[] secret, byte[] recipient) {
    byte[] cv = filled(32), proof = filled(192);
    Assert.assertFalse(library.librustzcashSaplingOutputProof(
        context, secret, D, recipient, scalar(6), 7, cv, proof));
    Assert.assertArrayEquals(filled(32), cv);
    Assert.assertArrayEquals(filled(192), proof);
  }

  @Test
  public void historicalCommitmentsAndKeyAgreementRemainCompatible() {
    for (int sign : new int[] {0, 128}) {
      byte[] identity = scalar(1);
      identity[31] = (byte) sign;
      Assert.assertTrue(library.librustzcashSaplingComputeCm(
          D, identity, 7, scalar(6), new byte[32]));
      byte[] shared = new byte[32];
      Assert.assertTrue(library.librustzcashSaplingKaAgree(identity, scalar(4), shared));
      Assert.assertArrayEquals(scalar(1), shared);
    }
  }
}
