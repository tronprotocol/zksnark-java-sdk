# Checked Sapling parameter initialization

The existing Java initialization method keeps its descriptor. Its JNI
implementation calls `librustzcash_init_zksnark_params_checked` and throws:

- `NullPointerException` for null paths/hashes.
- `IllegalArgumentException` for invalid paths or hash representations.
- `IllegalStateException` for file I/O, size, digest, parsing, conflicting
  initialization or unavailable parameter storage. Messages identify Rust's
  status code.

Unix paths use standard UTF-8 bytes and their actual byte length, including
supplementary characters. Windows paths retain UTF-16 code units. Embedded NULs
and unmatched surrogates are rejected. JNI leases/local references are released
on every return path; pending exceptions are preserved.

Only a successful call may mark initialization complete or start dependent
services. Repeating the same digests succeeds without rereading temporary files.
Different digests cannot replace an initialized set. A failed first initialization
can be retried. The Rust legacy void entry point still aborts on failure; this
JNI implementation no longer calls that entry point.

## Regression tests

Build the native library from this SDK commit and its pinned Rust submodule.
Then run `org.tron.common.zksnark.NativeInitializationTest` with:

```text
-Dinit.test.library=/absolute/path/to/rebuilt/libzksnarkjni.jnilib
```

Use the platform's `.so` path on Linux. The new test class is skipped when this
property is absent so it cannot accidentally test an old bundled library.
Include the compiled tests, JUnit/dependency JARs and `src/test/resources` on the
classpath. When running the existing SDK tests as well, point their loader at
the same rebuilt directory with `-Dlibrary.zksnarkjni.path=/absolute/directory`.

Each test starts a child JVM with `-Xcheck:jni`, a 512 MiB Java heap and a 90-second
deadline. Fixtures and crash diagnostics live in a private temporary directory
that the parent removes even when the child fails. The tests cover:

- Nulls, malformed hashes/paths, missing files, oversized files, digest mismatch
  and a correctly hashed empty file that cannot be parsed.
- Failure after the first file loads, followed by a successful retry.
- Eight simultaneous initializers, repeated calls after deleting temporary
  files, and rejection of conflicting digests without replacing the loaded set.
- Paths containing Chinese and supplementary Unicode characters.

CheckJNI warning checks cover the intervals containing SDK initialization calls.
Some old JDK 8 builds emit their own launcher/NIO warnings outside those intervals;
these were independently reproduced without loading the SDK library.

By default the tests use SDK parameter fixtures and their fixed expected hashes.
For production parameters, also supply these three properties:

```text
-Dinit.test.params=/absolute/path/to/production/params
-Dinit.test.spendHash=<trusted-production-spend-hash>
-Dinit.test.outputHash=<trusted-production-output-hash>
```

The four checked-in native resources are not rebuilt by editing JNI source or
the Rust submodule pointer. Before release, rebuild and test all supported
platforms, replace the packaged resources, and verify the libraries contained
in the final SDK JAR. A default Maven test pass against old resources does not
validate this initialization fix.
