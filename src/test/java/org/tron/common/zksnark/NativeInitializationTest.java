package org.tron.common.zksnark;

import java.io.InputStream;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;
import org.junit.Assert;
import org.junit.Assume;
import org.junit.BeforeClass;
import org.junit.Test;

/** Runs in child JVMs because native parameter initialization is process-global. */
public class NativeInitializationTest {
  private static final String SPEND_HASH = System.getProperty("init.test.spendHash",
      "8270785a1a0d0bc77196f000ee6d221c9c9894f55307bd9357c3f0105d31ca63991ab91324160d8f53e2bbd3c2633a6eb8bdf5205d822e7f3f73edac51b2b70c");
  private static final String OUTPUT_HASH = System.getProperty("init.test.outputHash",
      "657e3d38dbb5cb5e7dd2970e8b03d69b4787dd907285b5a7f0790dcc8072f60bf593b32cc2d1c030e00ff5ae64bf84c5c3beb84ddc841d48264b4a171744d028");
  private static final String EMPTY_HASH =
      "786a02f742015903c6c6fd852552d272912f4740e15847618a86e217f71f5419d25e1031afee585313896444934eb04b903a685b1448b755d56f701afe9be2ce";

  @BeforeClass
  public static void requireRebuiltLibrary() {
    // Never run crash regression cases against an implicitly selected old JNI.
    Assume.assumeNotNull(System.getProperty("init.test.library"));
  }

  @Test
  public void initializationFailuresThrowAndPermitRetry() throws Exception {
    runChild("failures");
  }

  @Test
  public void concurrentInitializationAndUnicodePathsSucceed() throws Exception {
    runChild("concurrent");
  }

  private static void runChild(String scenario) throws Exception {
    Path directory = Files.createTempDirectory("sapling-init-test-");
    Path log = directory.resolve("child.log");
    List<String> command = new ArrayList<>();
    command.add(Paths.get(System.getProperty("java.home"), "bin", "java").toString());
    command.add("-Xcheck:jni");
    command.add("-Xmx512m");
    command.add("-Dfile.encoding=UTF-8");
    command.add("-Dinit.test.library=" + System.getProperty("init.test.library"));
    for (String property : new String[]{"init.test.params", "init.test.spendHash", "init.test.outputHash"}) {
      if (System.getProperty(property) != null) {
        command.add("-D" + property + "=" + System.getProperty(property));
      }
    }
    command.add("-cp");
    command.add(System.getProperty("surefire.test.class.path", System.getProperty("java.class.path")));
    command.add(NativeInitializationTest.class.getName());
    command.add(scenario);
    command.add(directory.toString());
    Process child = null;
    try {
      ProcessBuilder builder = new ProcessBuilder(command).directory(directory.toFile())
          .redirectErrorStream(true).redirectOutput(log.toFile());
      // Entropy interposition belongs to a different regression suite.
      builder.environment().remove("DYLD_INSERT_LIBRARIES");
      child = builder.start();
      if (!child.waitFor(90, TimeUnit.SECONDS)) {
        child.destroyForcibly();
        child.waitFor(10, TimeUnit.SECONDS);
        Assert.fail("Initialization child JVM timed out: " + scenario);
      }
      String output = new String(Files.readAllBytes(log), StandardCharsets.UTF_8);
      Assert.assertEquals(output, 0, child.exitValue());
      Assert.assertTrue(output, output.contains("INITIALIZATION_OK " + scenario));
      // Some JDK 8 builds emit their own launcher/NIO CheckJNI warnings. Check
      // only the intervals containing our native calls, including concurrent ones.
      int active = 0;
      int calls = 0;
      for (String line : output.split("\\R")) {
        if (line.equals("JNI_INIT_BEGIN")) { ++active; ++calls; }
        else if (line.equals("JNI_INIT_END")) { --active; }
        else if (active > 0) {
          Assert.assertFalse(output, line.contains("WARNING") || line.contains("Warning:"));
        }
        Assert.assertTrue(output, active >= 0);
      }
      Assert.assertEquals(output, 0, active);
      Assert.assertTrue(output, calls > 0);
    } finally {
      if (child != null && child.isAlive()) {
        child.destroyForcibly();
        child.waitFor(10, TimeUnit.SECONDS);
      }
      // The child creates fixtures here so the parent can clean up even on abort.
      try (java.util.stream.Stream<Path> paths = Files.walk(directory)) {
        for (Path path : (Iterable<Path>) paths.sorted(java.util.Comparator.reverseOrder())::iterator) {
          Files.deleteIfExists(path);
        }
      }
    }
  }

  private static void initializeNative(Librustzcash library, String spend, String spendHash,
      String output, String outputHash) {
    System.out.println("JNI_INIT_BEGIN");
    try {
      library.librustzcashInitZksnarkParams(spend, spendHash, output, outputHash);
    } finally {
      System.out.println("JNI_INIT_END");
    }
  }

  private static void copyParameter(String name, Path destination) throws Exception {
    String configured = System.getProperty("init.test.params");
    if (configured != null) {
      Files.copy(Paths.get(configured, name), destination);
    } else {
      try (InputStream input = NativeInitializationTest.class.getClassLoader().getResourceAsStream("params/" + name)) {
        if (input == null) throw new IllegalStateException("Missing test parameter: " + name);
        Files.copy(input, destination);
      }
    }
  }

  private static void rejects(Class<? extends RuntimeException> type, String message, Runnable action) {
    try {
      action.run();
      Assert.fail("Initialization failure was reported as success");
    } catch (RuntimeException error) {
      Assert.assertTrue(error.toString(), type.isInstance(error));
      Assert.assertTrue(error.toString(), error.getMessage().contains(message));
    }
  }

  public static void main(String[] args) throws Exception {
    System.load(System.getProperty("init.test.library"));
    Librustzcash library = new Librustzcash();
    // Includes both multibyte BMP and supplementary characters; modified UTF-8
    // and UTF-16 length cannot correctly address these files on Unix.
    Path directory = Files.createDirectory(Paths.get(args[1], "\u53c2\u6570-\ud83d\udd10"));
    Path spend = directory.resolve("sapling-spend.params");
    Path output = directory.resolve("sapling-output.params");
    copyParameter("sapling-spend.params", spend);
    copyParameter("sapling-output.params", output);
    String sp = spend.toString();
    String op = output.toString();
    Runnable initialize = () -> initializeNative(library, sp, SPEND_HASH, op, OUTPUT_HASH);

    if ("failures".equals(args[0])) {
      String[][] nulls = {{null, SPEND_HASH, op, OUTPUT_HASH}, {sp, null, op, OUTPUT_HASH},
          {sp, SPEND_HASH, null, OUTPUT_HASH}, {sp, SPEND_HASH, op, null}};
      for (String[] values : nulls) {
        rejects(NullPointerException.class, "must not be null", () ->
            initializeNative(library, values[0], values[1], values[2], values[3]));
      }
      for (String path : new String[]{"", "x\u0000y", "x\ud800", "x\udc00"}) {
        rejects(IllegalArgumentException.class, "path", () ->
            initializeNative(library, path, SPEND_HASH, op, OUTPUT_HASH));
      }
      for (String hash : new String[]{"", "bad", SPEND_HASH.substring(1), SPEND_HASH + "0", "\u0000" + SPEND_HASH}) {
        rejects(IllegalArgumentException.class, "code 1", () ->
            initializeNative(library, sp, hash, op, OUTPUT_HASH));
      }
      Path empty = Files.createFile(directory.resolve("empty.params"));
      Path oversized = directory.resolve("oversized.params");
      try (RandomAccessFile file = new RandomAccessFile(oversized.toFile(), "rw")) {
        file.setLength(64L * 1024 * 1024 + 1);
      }
      rejects(IllegalStateException.class, "code 2", () ->
          initializeNative(library, directory.resolve("missing").toString(), SPEND_HASH, op, OUTPUT_HASH));
      rejects(IllegalStateException.class, "code 3", () ->
          initializeNative(library, oversized.toString(), SPEND_HASH, op, OUTPUT_HASH));
      rejects(IllegalStateException.class, "code 4", () ->
          initializeNative(library, empty.toString(), SPEND_HASH, op, OUTPUT_HASH));
      rejects(IllegalStateException.class, "code 5", () ->
          initializeNative(library, empty.toString(), EMPTY_HASH, op, OUTPUT_HASH));
      // A successful first-file load must not publish before the second succeeds.
      rejects(IllegalStateException.class, "code 5", () ->
          initializeNative(library, sp, SPEND_HASH, empty.toString(), EMPTY_HASH));
      initialize.run();
    } else if ("concurrent".equals(args[0])) {
      ExecutorService pool = Executors.newFixedThreadPool(8);
      CountDownLatch start = new CountDownLatch(1);
      List<Future<?>> results = new ArrayList<>();
      try {
        for (int i = 0; i < 8; ++i) {
          results.add(pool.submit(() -> { start.await(); initialize.run(); return null; }));
        }
        start.countDown();
        for (Future<?> result : results) result.get(60, TimeUnit.SECONDS);
      } finally {
        pool.shutdownNow();
      }
    } else {
      throw new IllegalArgumentException("Unknown scenario: " + args[0]);
    }
    Files.delete(spend);
    Files.delete(output);
    initialize.run(); // Same hashes succeed even after temporary files disappear.
    rejects(IllegalStateException.class, "code 6", () ->
        initializeNative(library, sp, EMPTY_HASH, op, OUTPUT_HASH));
    initialize.run(); // Conflicting requests did not replace the successful set.
    System.out.println("INITIALIZATION_OK " + args[0]);
  }
}
