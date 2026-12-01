package org.tron.common.zksnark;

import java.util.Arrays;
import org.junit.Assert;
import org.junit.Assume;
import org.junit.BeforeClass;
import org.junit.Test;

public class NativeRandomnessTest {
  private static Librustzcash library;
  private static native void setEntropyFailure(int bytesWritten);
  private static native int entropyFailureCalls();

  @BeforeClass
  public static void loadLibrary() {
    String nativeLibrary = System.getProperty("entropy.test.library");
    // Bundled libraries may predate these native input checks. Run only against
    // an explicitly rebuilt library; never send malformed inputs to an old JNI.
    Assume.assumeNotNull(nativeLibrary);
    String shim = System.getProperty("entropy.test.shim");
    if (shim != null) {
      System.load(shim);
    }
    System.load(nativeLibrary);
    library = new Librustzcash();
  }

  @Test
  public void generatesFreshScalars() {
    byte[] first = new byte[32];
    byte[] second = new byte[32];
    library.librustzcashSaplingGenerateR(first);
    library.librustzcashSaplingGenerateR(second);
    Assert.assertFalse(Arrays.equals(first, second));
  }

  @Test(expected = NullPointerException.class)
  public void rejectsNullOutput() {
    library.librustzcashSaplingGenerateR(null);
  }

  @Test
  public void rejectsWrongOutputLengthsWithoutWriting() {
    for (int length : new int[]{0, 31, 33}) {
      byte[] output = new byte[length];
      Arrays.fill(output, (byte) 9);
      byte[] saved = output.clone();
      try {
        library.librustzcashSaplingGenerateR(output);
        Assert.fail("invalid output length accepted");
      } catch (IllegalArgumentException expected) {
        Assert.assertArrayEquals(saved, output);
      }
    }
  }

  // Uses a test-only macOS interposer, never a hook in the shipped Rust library.
  // Start the JVM with DYLD_INSERT_LIBRARIES=<shim> and -Dentropy.test.shim=<shim>.
  @Test
  public void entropyFailureThrowsPreservesOutputAndAllowsRetry() {
    Assume.assumeNotNull(System.getProperty("entropy.test.shim"));
    for (int written : new int[]{0, 16, 32}) {
      byte[] output = new byte[32];
      Arrays.fill(output, (byte) 9);
      byte[] saved = output.clone();
      setEntropyFailure(written);
      try {
        try {
          library.librustzcashSaplingGenerateR(output);
          Assert.fail("system entropy failure was ignored");
        } catch (IllegalStateException expected) {
          Assert.assertTrue(expected.getMessage().contains("system entropy"));
        }
        Assert.assertEquals("must reach the actual OS entropy read", 1, entropyFailureCalls());
        Assert.assertArrayEquals(saved, output);
      } finally {
        setEntropyFailure(-1);
      }
      library.librustzcashSaplingGenerateR(output);
      Assert.assertFalse(Arrays.equals(saved, output));
    }
  }
}
