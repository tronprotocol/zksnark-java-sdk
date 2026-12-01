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
public class NativePanicBoundaryTest {
  @BeforeClass
  public static void requireRebuiltLibrary() {
    // Bundled native resources may predate the checked ABI; select a rebuilt JNI explicitly.
    Assume.assumeNotNull(System.getProperty("panic.test.library"));
  }

  @Test
  public void everyJniEntryPropagatesPanics() throws Exception { runChild("entries"); }

  @Test
  public void computedStateAndOutputsSurvivePanics() throws Exception { runChild("transaction"); }

  @Test
  public void initializationPanicFailsClosed() throws Exception { runChild("initialization"); }

  private static void runChild(String scenario) throws Exception {
    Path directory = Files.createTempDirectory("panic-boundary-test-");
    Path log = directory.resolve("child.log");
    Process child = null;
    try {
      child = new ProcessBuilder(
          Paths.get(System.getProperty("java.home"), "bin", "java").toString(),
          "-Xcheck:jni", "-Xmx512m",
          "-Dpanic.test.params=" + System.getProperty("panic.test.params", ""),
          "-Dpanic.test.spendHash=" + System.getProperty("panic.test.spendHash", ""),
          "-Dpanic.test.outputHash=" + System.getProperty("panic.test.outputHash", ""),
          "-Dpanic.test.library=" + System.getProperty("panic.test.library"),
          "-cp", System.getProperty("surefire.test.class.path", System.getProperty("java.class.path")),
          NativePanicBoundaryTest.class.getName(), scenario)
          .directory(directory.toFile()).redirectErrorStream(true).redirectOutput(log.toFile()).start();
      if (!child.waitFor(60, TimeUnit.SECONDS)) {
        child.destroyForcibly();
        child.waitFor(10, TimeUnit.SECONDS);
        Assert.fail("Panic boundary child JVM timed out: " + scenario);
      }
      String output = new String(Files.readAllBytes(log), StandardCharsets.UTF_8);
      Assert.assertEquals(output, 0, child.exitValue());
      Assert.assertTrue(output, output.contains("PANIC_OK " + scenario));
      // Some JDK 8 builds warn inside launcher/NIO code. Check our JNI calls only.
      int active = 0;
      int calls = 0;
      for (String line : output.split("\\R")) {
        if (line.equals("JNI_PANIC_BEGIN")) {
          ++active;
          ++calls;
        } else if (line.equals("JNI_PANIC_END")) {
          Assert.assertTrue(output, active > 0);
          --active;
        } else if (active > 0) {
          Assert.assertFalse(output, line.contains("WARNING") || line.contains("Warning:"));
        }
      }
      Assert.assertEquals(output, 0, active);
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

  // Implemented only in the test JNI, linked with Rust's ffi-panic-test feature.
  private static native void inject(int point);

  private static void call(Runnable action) {
    System.out.println("JNI_PANIC_BEGIN");
    try { action.run(); } finally { System.out.println("JNI_PANIC_END"); }
  }

  private static void panics(int point, Runnable action) {
    inject(point);
    try {
      call(action);
      Assert.fail("Rust panic was not propagated to Java");
    } catch (IllegalStateException expected) {
      Assert.assertTrue(expected.toString(), expected.getMessage().contains("panicked"));
    } finally { inject(0); }
  }

  private static byte[] bytes(int size) { return new byte[size]; }
  private static byte[] scalar(int value) { byte[] b = bytes(32); b[0] = (byte) value; return b; }
  private static byte[] filled(int size) { byte[] b = bytes(size); Arrays.fill(b, (byte) 9); return b; }
  private static void unchanged(byte[] b) { Assert.assertArrayEquals(filled(b.length), b); }

  private static void entries(Librustzcash l) throws Exception {
    final long p = l.librustzcashSaplingProvingCtxInit();
    final long v = l.librustzcashSaplingVerificationCtxInit();
    final byte[] result = filled(32), sig = filled(64), proof = filled(192);
    final byte[] key = filled(169), j = filled(11), address = filled(43);
    Runnable[] calls = {
      () -> l.librustzcashInitZksnarkParams("unused", repeat("0",128), "unused", repeat("0",128)),
      () -> l.librustzcashZip32XskMaster(bytes(32),32,key),
      () -> l.librustzcashZip32XskDerive(bytes(169),0,key),
      () -> l.librustzcashZip32XfvkAddress(bytes(169),bytes(11),j,address),
      () -> l.librustzcashAskToAk(bytes(32),result),
      () -> l.librustzcashSaplingComputeNf(bytes(11),bytes(32),0,bytes(32),bytes(32),bytes(32),0,result),
      () -> l.librustzcashNskToNk(bytes(32),result),
      () -> l.librustzcashSaplingGenerateR(result),
      () -> l.librustzcashSaplingKaDerivepublic(bytes(11),bytes(32),result),
      () -> l.librustzcashCrhIvk(bytes(32),bytes(32),result),
      () -> l.librustzcashSaplingKaAgree(bytes(32),bytes(32),result),
      () -> l.librustzcashCheckDiversifier(bytes(11)),
      () -> l.librustzcashIvkToPkd(bytes(32),bytes(11),result),
      () -> l.librustzcashSaplingComputeCm(bytes(11),bytes(32),0,bytes(32),result),
      () -> l.librustzcashSaplingProvingCtxInit(),
      () -> l.librustzcashSaplingSpendProof(p,bytes(32),bytes(32),bytes(11),bytes(32),bytes(32),0,bytes(32),bytes(1065),result,bytes(32),proof),
      () -> l.librustzcashSaplingOutputProof(p,bytes(32),bytes(11),bytes(32),bytes(32),0,result,proof),
      () -> l.librustzcashSaplingSpendSig(bytes(32),bytes(32),bytes(32),sig),
      () -> l.librustzcashSaplingBindingSig(p,0,bytes(32),sig),
      () -> l.librustzcashSaplingProvingCtxFree(p),
      () -> l.librustzcashSaplingVerificationCtxInit(),
      () -> l.librustzcashSaplingCheckSpend(v,bytes(32),bytes(32),bytes(32),bytes(32),bytes(192),bytes(64),bytes(32)),
      () -> l.librustzcashSaplingCheckOutput(v,bytes(32),bytes(32),bytes(32),bytes(192)),
      () -> l.librustzcashSaplingFinalCheck(v,0,bytes(64),bytes(32)),
      () -> l.librustzcashSaplingCheckSpendNew(bytes(32),bytes(32),bytes(32),bytes(32),bytes(192),bytes(64),bytes(32)),
      () -> l.librustzcashSaplingCheckOutputNew(bytes(32),bytes(32),bytes(32),bytes(192)),
      () -> l.librustzcashSaplingFinalCheckNew(0,bytes(64),bytes(32),bytes(32),32,bytes(32),32),
      () -> l.librustzcashSaplingVerificationCtxFree(v),
      () -> l.librustzcashMerkleHash(0,bytes(32),bytes(32),result),
      () -> l.librustzcashTreeUncommitted(result),
      () -> l.librustzcashToScalar(bytes(64),result)
    };
    try {
      Assert.assertEquals(31, calls.length);
      for (Runnable action : calls) {
        panics(1, action);
        for (byte[] out : new byte[][]{result,sig,proof,key,j,address}) unchanged(out);
        call(() -> l.librustzcashTreeUncommitted(bytes(32)));
      }
      for (int point : new int[]{2,3,4,5}) {
        panics(point, () -> l.librustzcashTreeUncommitted(result));
        unchanged(result);
        call(() -> l.librustzcashTreeUncommitted(bytes(32)));
      }
      // No injection: exercise real panic sites in the ordinary implementation.
      panics(0, () -> l.librustzcashMerkleHash(63,bytes(32),bytes(32),result));
      byte[] invalidKey = new byte[169]; Arrays.fill(invalidKey, (byte) 255);
      panics(0, () -> l.librustzcashZip32XskDerive(invalidKey,0,key));
      unchanged(result); unchanged(key);
      java.util.concurrent.ExecutorService executor = java.util.concurrent.Executors.newFixedThreadPool(2);
      try {
        java.util.concurrent.Future<?> first = executor.submit(() -> {
          for (int i=0;i<10;++i) panics(1, () -> l.librustzcashTreeUncommitted(bytes(32)));
        });
        java.util.concurrent.Future<?> second = executor.submit(() -> {
          for (int i=0;i<10;++i) call(() -> l.librustzcashTreeUncommitted(bytes(32)));
        });
        first.get(10, TimeUnit.SECONDS); second.get(10, TimeUnit.SECONDS);
      } finally { executor.shutdownNow(); }
    } finally {
      l.librustzcashSaplingProvingCtxFree(p);
      l.librustzcashSaplingVerificationCtxFree(v);
    }
  }

  private static String repeat(String s, int n) { return new String(new char[n]).replace("\0",s); }

  static void initialize(Librustzcash l) throws Exception {
    String directory = System.getProperty("panic.test.params", "");
    String sh = System.getProperty("panic.test.spendHash", "");
    String oh = System.getProperty("panic.test.outputHash", "");
    if (directory.isEmpty()) directory = Paths.get(NativePanicBoundaryTest.class.getResource("/params").toURI()).toString();
    if (sh.isEmpty()) sh = "8270785a1a0d0bc77196f000ee6d221c9c9894f55307bd9357c3f0105d31ca63991ab91324160d8f53e2bbd3c2633a6eb8bdf5205d822e7f3f73edac51b2b70c";
    if (oh.isEmpty()) oh = "657e3d38dbb5cb5e7dd2970e8b03d69b4787dd907285b5a7f0790dcc8072f60bf593b32cc2d1c030e00ff5ae64bf84c5c3beb84ddc841d48264b4a171744d028";
    final String dir=directory, spendHash=sh, outputHash=oh;
    call(() -> l.librustzcashInitZksnarkParams(Paths.get(dir,"sapling-spend.params").toString(),spendHash,
        Paths.get(dir,"sapling-output.params").toString(),outputHash));
  }

  private static void initialization(Librustzcash l) throws Exception {
    inject(6);
    try { initialize(l); Assert.fail("Initialization panic ignored"); }
    catch (IllegalStateException expected) { Assert.assertTrue(expected.getMessage().contains("code 8")); }
    try { initialize(l); Assert.fail("Poisoned parameter store accepted a retry"); }
    catch (IllegalStateException expected) { Assert.assertTrue(expected.getMessage().contains("code 7")); }
    Assert.assertFalse(l.librustzcashSaplingCheckOutputNew(bytes(32),bytes(32),bytes(32),bytes(192)));
    call(() -> l.librustzcashTreeUncommitted(bytes(32))); // Stateless operations still work.
  }

  private static void transaction(Librustzcash l) throws Exception {
    initialize(l);
    byte[] ak=bytes(32),nk=bytes(32),ivk=bytes(32),pkd=bytes(32);
    byte[] d={(byte)0x4c,0x41,(byte)0x8c,(byte)0xf6,0x5a,0x72,0x10,(byte)0xd9,(byte)0xb6,0x65,(byte)0x88};
    l.librustzcashAskToAk(scalar(1),ak); l.librustzcashNskToNk(scalar(2),nk);
    l.librustzcashCrhIvk(ak,nk,ivk); Assert.assertTrue(l.librustzcashIvkToPkd(ivk,d,pkd));
    byte[] root=bytes(32),nf=bytes(32),witness=bytes(1065),sighash=bytes(32);
    Assert.assertTrue(l.librustzcashSaplingComputeCm(d,pkd,10,scalar(5),root));
    l.librustzcashSaplingComputeNf(d,pkd,10,scalar(5),ak,nk,0,nf);
    witness[0]=32;
    for (int depth=0;depth<32;++depth) {
      witness[1+33*depth]=32;
      byte[] parent=bytes(32); l.librustzcashMerkleHash(depth,root,bytes(32),parent); root=parent;
    }
    final byte[] anchor=root;
    long p=l.librustzcashSaplingProvingCtxInit(),v=l.librustzcashSaplingVerificationCtxInit();
    byte[] scv=filled(32),rk=filled(32),sp=filled(192),ocv=filled(32),op=filled(192);
    try {
      Runnable spend=() -> Assert.assertTrue(l.librustzcashSaplingSpendProof(p,ak,scalar(2),d,scalar(5),scalar(3),10,anchor,witness,scv,rk,sp));
      panics(2,spend); unchanged(scv); unchanged(rk); unchanged(sp);
      call(spend);
      Runnable output=() -> Assert.assertTrue(l.librustzcashSaplingOutputProof(p,scalar(4),d,pkd,scalar(6),7,ocv,op));
      panics(2,output); unchanged(ocv); unchanged(op);
      call(output);
      byte[] sig=bytes(64),binding=bytes(64),cm=bytes(32),epk=bytes(32);
      Assert.assertTrue(l.librustzcashSaplingSpendSig(scalar(1),scalar(3),sighash,sig));
      Assert.assertTrue(l.librustzcashSaplingBindingSig(p,3,sighash,binding));
      Assert.assertTrue(l.librustzcashSaplingComputeCm(d,pkd,7,scalar(6),cm));
      Assert.assertTrue(l.librustzcashSaplingKaDerivepublic(d,scalar(4),epk));
      Runnable checkSpend=() -> Assert.assertTrue(l.librustzcashSaplingCheckSpend(v,scv,anchor,nf,rk,sp,sig,sighash));
      panics(2,checkSpend); call(checkSpend);
      Runnable checkOutput=() -> Assert.assertTrue(l.librustzcashSaplingCheckOutput(v,ocv,cm,epk,op));
      panics(2,checkOutput); call(checkOutput);
      Assert.assertTrue(l.librustzcashSaplingFinalCheck(v,3,binding,sighash));
      // An independent context verifies the same transaction and binding signature.
      long clean=l.librustzcashSaplingVerificationCtxInit();
      try {
        Assert.assertTrue(l.librustzcashSaplingCheckSpend(clean,scv,anchor,nf,rk,sp,sig,sighash));
        Assert.assertTrue(l.librustzcashSaplingCheckOutput(clean,ocv,cm,epk,op));
        Assert.assertTrue(l.librustzcashSaplingFinalCheck(clean,3,binding,sighash));
      } finally { l.librustzcashSaplingVerificationCtxFree(clean); }
    } finally { l.librustzcashSaplingProvingCtxFree(p); l.librustzcashSaplingVerificationCtxFree(v); }
  }

  public static void main(String[] args) throws Exception {
    System.load(System.getProperty("panic.test.library"));
    Librustzcash l=new Librustzcash();
    if (args[0].equals("entries")) entries(l);
    else if (args[0].equals("transaction")) transaction(l);
    else if (args[0].equals("initialization")) initialization(l);
    else throw new IllegalArgumentException(args[0]);
    System.out.println("PANIC_OK " + args[0]);
  }
}
