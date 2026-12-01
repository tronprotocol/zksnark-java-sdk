package org.tron.common.zksnark;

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
public class NativeProvingResourcesTest {
  @BeforeClass
  public static void requireRebuiltLibrary() {
    // Bundled native resources may predate the checked ABI; select a rebuilt JNI explicitly.
    Assume.assumeNotNull(System.getProperty("resources.test.library"));
  }

  @Test
  public void memoryBudgetRejectsAndAllowsSameContextRetry() throws Exception { runChild("memory"); }
  @Test
  public void countLimitRejectsEvenWithMemoryAvailable() throws Exception { runChild("count"); }
  @Test
  public void concurrentCallersCannotBypassAdmission() throws Exception { runChild("concurrent"); }
  @Test
  public void malformedConfigurationFailsClosed() throws Exception { runChild("invalid"); }

  private static void runChild(String scenario) throws Exception {
    Path directory = Files.createTempDirectory("proving-resource-test-");
    Path log = directory.resolve("child.log");
    Process child = null;
    try {
      ProcessBuilder builder = new ProcessBuilder(
          Paths.get(System.getProperty("java.home"), "bin", "java").toString(),
          "-Xcheck:jni", "-Xmx512m",
          "-Dpanic.test.params=" + System.getProperty("panic.test.params", ""),
          "-Dpanic.test.spendHash=" + System.getProperty("panic.test.spendHash", ""),
          "-Dpanic.test.outputHash=" + System.getProperty("panic.test.outputHash", ""),
          "-Dresources.test.library=" + System.getProperty("resources.test.library"),
          "-cp", System.getProperty("surefire.test.class.path", System.getProperty("java.class.path")),
          NativeProvingResourcesTest.class.getName(), scenario)
          .directory(directory.toFile()).redirectErrorStream(true).redirectOutput(log.toFile());
      builder.environment().put("TRON_SAPLING_MAX_PROOFS", scenario.equals("count") ? "1" : "2");
      builder.environment().put("TRON_SAPLING_MEMORY_BUDGET_MIB", scenario.equals("count") ? "4096" : "256");
      builder.environment().put("TRON_SAPLING_WORKER_THREADS", scenario.equals("invalid") ? "0" : "2");
      child = builder.start();
      if (!child.waitFor(60, TimeUnit.SECONDS)) {
        child.destroyForcibly();
        child.waitFor(10, TimeUnit.SECONDS);
        Assert.fail("Proving resource child JVM timed out: " + scenario);
      }
      String output = new String(Files.readAllBytes(log), StandardCharsets.UTF_8);
      Assert.assertEquals(output, 0, child.exitValue());
      Assert.assertTrue(output, output.contains("RESOURCE_OK " + scenario));
      // Some JDK 8 builds warn inside launcher/NIO code. Check our JNI calls only.
      int active = 0;
      int calls = 0;
      for (String line : output.split("\\R")) {
        if (line.equals("JNI_RESOURCE_BEGIN")) {
          ++active;
          ++calls;
        } else if (line.equals("JNI_RESOURCE_END")) {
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

  private static native long reserve(boolean output);
  private static native void release(long reservation);

  private static boolean call(java.util.function.BooleanSupplier action) {
    System.out.println("JNI_RESOURCE_BEGIN");
    try { return action.getAsBoolean(); } finally { System.out.println("JNI_RESOURCE_END"); }
  }
  private static byte[] scalar(int n) { byte[] b=new byte[32]; b[0]=(byte)n; return b; }
  private static byte[] filled(int n) { byte[] b=new byte[n]; Arrays.fill(b,(byte)9); return b; }
  private static void unchanged(byte[] b) { Assert.assertArrayEquals(filled(b.length),b); }

  private static class Fixture {
    final Librustzcash l;
    final byte[] d={(byte)0x4c,0x41,(byte)0x8c,(byte)0xf6,0x5a,0x72,0x10,(byte)0xd9,(byte)0xb6,0x65,(byte)0x88};
    final byte[] ak=new byte[32],nk=new byte[32],pkd=new byte[32],cm=new byte[32],epk=new byte[32];
    final byte[] anchor=new byte[32],nf=new byte[32],witness=new byte[1065],sighash=new byte[32];
    Fixture(Librustzcash l) {
      this.l=l;
      byte[] ivk=new byte[32];
      l.librustzcashAskToAk(scalar(1),ak); l.librustzcashNskToNk(scalar(2),nk);
      l.librustzcashCrhIvk(ak,nk,ivk); Assert.assertTrue(l.librustzcashIvkToPkd(ivk,d,pkd));
      Assert.assertTrue(l.librustzcashSaplingComputeCm(d,pkd,7,scalar(6),cm));
      Assert.assertTrue(l.librustzcashSaplingKaDerivepublic(d,scalar(4),epk));
      Assert.assertTrue(l.librustzcashSaplingComputeCm(d,pkd,10,scalar(5),anchor));
      l.librustzcashSaplingComputeNf(d,pkd,10,scalar(5),ak,nk,0,nf);
      witness[0]=32;
      for(int depth=0;depth<32;++depth) {
        witness[1+33*depth]=32;
        byte[] next=new byte[32]; l.librustzcashMerkleHash(depth,anchor,new byte[32],next);
        System.arraycopy(next,0,anchor,0,32);
      }
    }
    boolean output(long p,byte[] cv,byte[] proof) {
      return call(() -> l.librustzcashSaplingOutputProof(p,scalar(4),d,pkd,scalar(6),7,cv,proof));
    }
    boolean spend(long p,byte[] cv,byte[] rk,byte[] proof) {
      return call(() -> l.librustzcashSaplingSpendProof(p,ak,scalar(2),d,scalar(5),scalar(3),10,anchor,witness,cv,rk,proof));
    }
    boolean checkOutput(long v,byte[] cv,byte[] proof) {
      return call(() -> l.librustzcashSaplingCheckOutput(v,cv,cm,epk,proof));
    }
  }

  private static void saturation(Librustzcash l, boolean count) throws Exception {
    NativePanicBoundaryTest.initialize(l);
    Fixture f=new Fixture(l);
    long p=l.librustzcashSaplingProvingCtxInit(),v=l.librustzcashSaplingVerificationCtxInit();
    long held=0;
    byte[] firstCv=new byte[32],firstProof=new byte[192];
    byte[] cv=filled(32),rk=filled(32),proof=filled(192),ocv=filled(32),op=filled(192);
    try {
      Assert.assertTrue(f.output(p,firstCv,firstProof)); // Nonempty proving state.
      held=reserve(count); // Count mode: 128 MiB used out of 4096; memory mode: 256/256.
      Assert.assertNotEquals(0,held);
      Assert.assertFalse(f.output(p,ocv,op));
      Assert.assertFalse(f.spend(p,cv,rk,proof));
      for(byte[] b:new byte[][]{cv,rk,proof,ocv,op}) unchanged(b);
      // Genuine proof verification succeeds while proving admission is saturated.
      Assert.assertTrue(f.checkOutput(v,firstCv,firstProof));
      release(held); held=0;
      Assert.assertTrue(f.spend(p,cv,rk,proof));
      Assert.assertTrue(f.output(p,ocv,op));
      byte[] sig=new byte[64],binding=new byte[64];
      Assert.assertTrue(l.librustzcashSaplingSpendSig(scalar(1),scalar(3),f.sighash,sig));
      Assert.assertTrue(l.librustzcashSaplingBindingSig(p,-4,f.sighash,binding)); // 10 - 7 - 7
      Assert.assertTrue(call(() -> l.librustzcashSaplingCheckSpend(v,cv,f.anchor,f.nf,rk,proof,sig,f.sighash)));
      Assert.assertTrue(f.checkOutput(v,ocv,op));
      Assert.assertTrue(call(() -> l.librustzcashSaplingFinalCheck(v,-4,binding,f.sighash)));
    } finally {
      if(held!=0) release(held);
      l.librustzcashSaplingProvingCtxFree(p); l.librustzcashSaplingVerificationCtxFree(v);
    }
  }

  private static void concurrent(Librustzcash l) throws Exception {
    NativePanicBoundaryTest.initialize(l);
    Fixture f=new Fixture(l);
    long first=reserve(true),second=reserve(true);
    Assert.assertNotEquals(0,first); Assert.assertNotEquals(0,second);
    java.util.concurrent.ExecutorService executor=java.util.concurrent.Executors.newFixedThreadPool(8);
    java.util.List<java.util.concurrent.Future<?>> calls=new java.util.ArrayList<>();
    try {
      for(int i=0;i<8;++i) calls.add(executor.submit(() -> {
        long p=l.librustzcashSaplingProvingCtxInit();
        byte[] cv=filled(32),proof=filled(192);
        try {
          Assert.assertFalse(f.output(p,cv,proof)); unchanged(cv); unchanged(proof);
        } finally { l.librustzcashSaplingProvingCtxFree(p); }
      }));
      for(java.util.concurrent.Future<?> result:calls) result.get(10,TimeUnit.SECONDS);
    } finally { executor.shutdownNow(); release(first); release(second); }
    long p=l.librustzcashSaplingProvingCtxInit();
    try { Assert.assertTrue(f.output(p,new byte[32],new byte[192])); }
    finally { l.librustzcashSaplingProvingCtxFree(p); }
  }

  private static void invalid(Librustzcash l) throws Exception {
    NativePanicBoundaryTest.initialize(l);
    Fixture f=new Fixture(l);
    long p=l.librustzcashSaplingProvingCtxInit();
    byte[] cv=filled(32),proof=filled(192);
    try {
      for(int i=0;i<2;++i) {
        try { f.output(p,cv,proof); Assert.fail("Invalid configuration accepted"); }
        catch(IllegalStateException expected) { Assert.assertTrue(expected.getMessage().contains("resource configuration")); }
        unchanged(cv); unchanged(proof);
      }
      Assert.assertTrue(l.librustzcashCheckDiversifier(f.d));
    } finally { l.librustzcashSaplingProvingCtxFree(p); }
  }

  public static void main(String[] args) throws Exception {
    System.load(System.getProperty("resources.test.library"));
    Librustzcash l=new Librustzcash();
    if(args[0].equals("memory")) saturation(l,false);
    else if(args[0].equals("count")) saturation(l,true);
    else if(args[0].equals("concurrent")) concurrent(l);
    else if(args[0].equals("invalid")) invalid(l);
    else throw new IllegalArgumentException(args[0]);
    System.out.println("RESOURCE_OK "+args[0]);
  }
}
