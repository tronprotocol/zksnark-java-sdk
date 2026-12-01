# Native entropy failure regression

`NativeRandomnessTest` checks scalar generation and output validation. Its entropy
failure case uses `entropy_failure_macos.cpp` to intercept the actual `getentropy`
call made by the release Rust library. The interposer is test-only and must never
be linked into the distributed JNI library. Failure state is local to the Java
calling thread; other JVM threads continue using the real entropy source.

Build the JNI library against the matching Rust revision that exports
`librustzcash_sapling_generate_r_checked`. Merely changing Java sources or using
the old bundled JNI library does not exercise this fix. The Rust revision is pinned by the SDK submodule. Rebuild the bundled native
libraries before releasing the SDK.

On macOS:

1. Compile the Java test with `javac -h <headers-dir>` to generate
   `org_tron_common_zksnark_NativeRandomnessTest.h`.
2. Compile `entropy_failure_macos.cpp` as a dynamic library, including that header
   directory and the JDK `include` and `include/darwin` directories. Match the
   architecture of the JVM and the rebuilt JNI library.
3. Start JUnit with `DYLD_INSERT_LIBRARIES=<absolute-shim-path>`,
   `-Dentropy.test.shim=<absolute-shim-path>`, and
   `-Dentropy.test.library=<absolute-rebuilt-JNI-path>`.
4. Run `org.tron.common.zksnark.NativeRandomnessTest`. The failure case injects
   errors before writing, after 16 bytes, and after all 32 seed bytes. It requires
   exactly one intercepted read, an `IllegalStateException`, unchanged output,
   and a successful retry after injection is disabled.

When also running the existing SDK test classes, set
`-Dlibrary.zksnarkjni.path=<rebuilt-JNI-directory>` so their HawtJNI loader uses
the same rebuilt library. Include `src/test/resources` on the test classpath for
Sapling parameters. Without `entropy.test.library`, the entire test class is
skipped to avoid running malformed-input tests against an old bundled JNI. With
a rebuilt library but no `entropy.test.shim`, only the injected-failure case is
skipped. Such a pass does not establish coverage of entropy failure.

The macOS interposer does not test Linux system calls. Rust tests independently
inject complete and partial seed-read failures and exercise the checked native
entry points. Run the real-parameter proof test separately from the Rust library
directory (the hashes in the test match this SDK's `src/test/resources/params`):

```sh
SAPLING_TEST_PARAMS_DIR=/absolute/path/to/sdk/src/test/resources/params \
  cargo test --locked -p librustzcash --lib \
  entropy_tests::proof_entropy_errors_with_parameters -- --ignored --exact
```
