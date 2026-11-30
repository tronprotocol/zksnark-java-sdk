package org.tron.common.zksnark;

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.concurrent.TimeUnit;
import org.junit.Assert;
import org.junit.Assume;
import org.junit.BeforeClass;
import org.junit.Test;

/** Child JVMs contain regressions that would otherwise abort the test runner. */
public class NativeMerkleHashTest {
  @BeforeClass
  public static void requireRebuiltLibrary() {
    // Bundled native resources may predate the checked ABI; select a rebuilt JNI explicitly.
    Assume.assumeNotNull(System.getProperty("merkle.test.library"));
  }

  @Test
  public void allValidDepthsAndAliasingPreserveResults() throws Exception {
    runChild("valid");
  }

  @Test
  public void invalidInputsThrowPreserveOutputAndPermitRetry() throws Exception {
    runChild("invalid");
  }

  private static void runChild(String scenario) throws Exception {
    Path directory = Files.createTempDirectory("merkle-hash-test-");
    Path log = directory.resolve("child.log");
    Process child = null;
    try {
      child = new ProcessBuilder(
          Paths.get(System.getProperty("java.home"), "bin", "java").toString(),
          "-Xcheck:jni", "-Xmx128m",
          "-Dmerkle.test.library=" + System.getProperty("merkle.test.library"),
          "-cp", System.getProperty("surefire.test.class.path", System.getProperty("java.class.path")),
          NativeMerkleHashTest.class.getName(), scenario)
          .directory(directory.toFile()).redirectErrorStream(true).redirectOutput(log.toFile()).start();
      if (!child.waitFor(60, TimeUnit.SECONDS)) {
        child.destroyForcibly();
        child.waitFor(10, TimeUnit.SECONDS);
        Assert.fail("Merkle hash child JVM timed out: " + scenario);
      }
      String output = new String(Files.readAllBytes(log), StandardCharsets.UTF_8);
      Assert.assertEquals(output, 0, child.exitValue());
      Assert.assertTrue(output, output.contains("MERKLE_OK " + scenario));
      // Some JDK 8 builds warn inside launcher/NIO code. Check our JNI calls only.
      boolean active = false;
      int calls = 0;
      for (String line : output.split("\\R")) {
        if (line.equals("JNI_MERKLE_BEGIN")) {
          Assert.assertFalse(output, active);
          active = true;
          ++calls;
        } else if (line.equals("JNI_MERKLE_END")) {
          Assert.assertTrue(output, active);
          active = false;
        } else if (active) {
          Assert.assertFalse(output, line.contains("WARNING") || line.contains("Warning:"));
        }
      }
      Assert.assertFalse(output, active);
      Assert.assertTrue(output, calls > 0);
    } finally {
      if (child != null && child.isAlive()) {
        child.destroyForcibly();
        child.waitFor(10, TimeUnit.SECONDS);
      }
      try (java.util.stream.Stream<Path> paths = Files.walk(directory)) {
        for (Path path : (Iterable<Path>) paths.sorted(java.util.Comparator.reverseOrder())::iterator) {
          Files.deleteIfExists(path);
        }
      }
    }
  }

  private static void hash(Librustzcash library, int depth, byte[] a, byte[] b, byte[] result) {
    System.out.println("JNI_MERKLE_BEGIN");
    try {
      library.librustzcashMerkleHash(depth, a, b, result);
    } finally {
      System.out.println("JNI_MERKLE_END");
    }
  }

  private static byte[] decode(String text) {
    Assert.assertEquals(64, text.length());
    byte[] bytes = new byte[32];
    for (int i = 0; i < 32; ++i) {
      bytes[i] = (byte) Integer.parseInt(text.substring(2 * i, 2 * i + 2), 16);
    }
    return bytes;
  }

  private static void valid(Librustzcash library) throws Exception {
    int[] counts = new int[63];
    try (BufferedReader reader = new BufferedReader(new InputStreamReader(
        NativeMerkleHashTest.class.getResourceAsStream("/merkle_hash_vectors.txt"),
        StandardCharsets.US_ASCII))) {
      for (String line; (line = reader.readLine()) != null;) {
        if (line.startsWith("#")) continue;
        String[] fields = line.split("\\s+");
        int depth = Integer.parseInt(fields[0]);
        byte[] a = decode(fields[1]), b = decode(fields[2]), expected = decode(fields[3]);
        byte[] result = new byte[32];
        hash(library, depth, a, b, result);
        Assert.assertArrayEquals(expected, result);
        Assert.assertArrayEquals(decode(fields[1]), a);
        Assert.assertArrayEquals(decode(fields[2]), b);
        byte[] left = a.clone(), right = b.clone();
        hash(library, depth, left, b, left);
        Assert.assertArrayEquals(expected, left);
        hash(library, depth, a, right, right);
        Assert.assertArrayEquals(expected, right);
        hash(library, depth, a, a, result);
        byte[] both = a.clone();
        hash(library, depth, both, both, both);
        Assert.assertArrayEquals(result, both);
        ++counts[depth];
      }
    }
    for (int count : counts) Assert.assertEquals(3, count);
  }

  private static void rejects(Librustzcash library, Class<? extends RuntimeException> type,
      int depth, byte[] a, byte[] b, byte[] result) {
    byte[][] arrays = {a, b, result};
    byte[][] before = new byte[3][];
    for (int i = 0; i < 3; ++i) before[i] = arrays[i] == null ? null : arrays[i].clone();
    try {
      hash(library, depth, a, b, result);
      Assert.fail("Invalid Merkle hash input was accepted");
    } catch (RuntimeException error) {
      Assert.assertTrue(error.toString(), type.isInstance(error));
    }
    for (int i = 0; i < 3; ++i) Assert.assertArrayEquals(before[i], arrays[i]);
    byte[] retry = new byte[32];
    hash(library, 62, new byte[32], new byte[32], retry);
    Assert.assertArrayEquals(retryExpected, retry);
  }

  private static byte[] retryExpected;

  private static void invalid(Librustzcash library) {
    retryExpected = new byte[32];
    hash(library, 62, new byte[32], new byte[32], retryExpected);
    for (int depth : new int[]{-1, Integer.MIN_VALUE, 63, 64, Integer.MAX_VALUE}) {
      for (byte sentinel : new byte[]{0, 9, (byte) 255}) {
        byte[] output = new byte[32];
        Arrays.fill(output, sentinel);
        rejects(library, IllegalArgumentException.class, depth, new byte[32], new byte[32], output);
        rejects(library, IllegalArgumentException.class, depth, output, output, output);
      }
    }
    for (int position = 0; position < 3; ++position) {
      byte[][] arrays = {new byte[32], new byte[32], new byte[32]};
      Arrays.fill(arrays[2], (byte) 9);
      arrays[position] = null;
      rejects(library, NullPointerException.class, 0, arrays[0], arrays[1], arrays[2]);
      for (int length : new int[]{0, 31, 33}) {
        arrays[position] = new byte[length];
        rejects(library, IllegalArgumentException.class, 0, arrays[0], arrays[1], arrays[2]);
      }
    }
  }

  public static void main(String[] args) throws Exception {
    System.load(System.getProperty("merkle.test.library"));
    Librustzcash library = new Librustzcash();
    if ("valid".equals(args[0])) valid(library);
    else if ("invalid".equals(args[0])) invalid(library);
    else throw new IllegalArgumentException(args[0]);
    System.out.println("MERKLE_OK " + args[0]);
  }
}
