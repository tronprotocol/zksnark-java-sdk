import java.io.File;
import java.net.JarURLConnection;
import java.net.URL;
import org.tron.common.zksnark.LibrustzcashWrapper;
import org.tron.core.zen.ZksnarkInitService;

public final class SaplingStartupSmoke {
  public static void main(String[] args) throws Exception {
    File sdk = new File(args[0]).getCanonicalFile();
    URL wrapper = LibrustzcashWrapper.class.getProtectionDomain().getCodeSource().getLocation();
    URL nativeResource = LibrustzcashWrapper.class.getClassLoader()
        .getResource("META-INF/native/linux64/libzksnarkjni.so");
    if (nativeResource == null || !sdk.equals(new File(wrapper.toURI()).getCanonicalFile())
        || !sdk.equals(new File(((JarURLConnection) nativeResource.openConnection())
            .getJarFileURL().toURI()).getCanonicalFile())) {
      throw new IllegalStateException("The SDK classes and native library must come from " + sdk);
    }
    ZksnarkInitService.librustzcashInitZksnarkParams();
    System.out.println("java-tron Sapling initialization passed with " + sdk);
  }
}
