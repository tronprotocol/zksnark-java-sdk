package org.tron.common.zksnark;

import java.util.Arrays;
import org.junit.Assert;
import org.junit.Test;

public class Zip32DerivationTest {
  private final Librustzcash api = LibrustzcashWrapper.getInstance();

  @Test
  public void derivesTheSameHardenedChildThroughBothInterfaces() {
    byte[] parent = new byte[169];
    byte[] child = new byte[169];
    byte[] legacy = new byte[169];
    api.librustzcashZip32XskMaster(new byte[32], 32, parent);
    Assert.assertTrue(api.librustzcashZip32XskDeriveChecked(parent, 0x80000000, child));
    api.librustzcashZip32XskDerive(parent, 0x80000000, legacy);
    Assert.assertEquals(1, child[0]);
    Assert.assertArrayEquals(child, legacy);
  }

  @Test
  public void rejectionPreservesTheDestination() {
    byte[] output = new byte[169];
    Arrays.fill(output, (byte) 7);
    byte[] original = output.clone();
    Assert.assertFalse(api.librustzcashZip32XskDeriveChecked(null, 0, output));
    Assert.assertFalse(api.librustzcashZip32XskDeriveChecked(new byte[168], 0, output));
    byte[] parent = new byte[169];
    api.librustzcashZip32XskMaster(new byte[32], 32, parent);
    parent[0] = (byte) 255;
    Assert.assertFalse(api.librustzcashZip32XskDeriveChecked(parent, 0, output));
    Assert.assertThrows(IllegalArgumentException.class,
        () -> api.librustzcashZip32XskDerive(parent, 0, output));
    Assert.assertArrayEquals(original, output);
  }
}
