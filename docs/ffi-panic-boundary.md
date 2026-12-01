# Rust panic propagation through JNI

All 31 `LibrustzcashJNI` methods now read Rust's per-thread boundary status and
propagate caught panics as `IllegalStateException`. An existing Java exception is
preserved. The scope guard runs after resource cleanup. Java signatures are
unchanged; invalid proofs still return `false` through their boolean APIs.

The eleven native void operations now use checked Rust counterparts. A false
return is propagated even if no panic status accompanies it. Initialization
uses its existing checked interface and maps panic status 8 to an exception.
This branch includes the checked initialization prerequisite from SDK PR #21;
it does not edit that PR or the independent randomness/Merkle PRs.

The pinned Rust revision must be used: it provides `panic = 'unwind'`, internal
FFI capture, staged outputs and context copies, and atomic parameter publication.
Rebinding against an older library is not supported. Old Rust void exports keep
their fatal failure behavior for callers that cannot observe an error.

## Fault-injection regression suite

Use a fresh test build directory and the normal repository prerequisites
(including `JAVA_HOME`, CMake, Cargo, and libsodium build tools):

```sh
git submodule update --init rust/librustzcash
cmake -S cpp -B cpp/build-panic-tests -DZKSNARK_PANIC_TESTS=ON
cmake --build cpp/build-panic-tests
mvn test -Dtest=NativePanicBoundaryTest \
  -Dpanic.test.library=/absolute/path/to/test/libzksnarkjni.dylib
```

Select the actual generated library filename (`.so` on Linux). The option enables
Rust's `ffi-panic-test` feature, adds `src/test/native/PanicBridge.cpp`, isolates
Rust build artifacts, and disables installation of the test JNI. Never copy this
library into packaged resources. With the option off, the bridge and Rust
injection symbol are absent. The regression class skips unless a library path is
explicitly supplied; pointing it at an ordinary library fails for the missing
test bridge, rather than silently skipping fault injection.

Three isolated child JVM scenarios run with `-Xcheck:jni`:

- All 31 JNI methods propagate an injected panic. Output sentinels survive,
  later calls succeed, statuses stay thread-local, and both CPU-pool/scoped-worker
  panics and panic-payload destructor failures are contained.
- Real Spend/Output proofs panic after computation, before publication. Arrays
  retain their old values. Retrying proving and verification on the same contexts
  completes a valid transaction and binding-signature check; a fresh verification
  context also accepts it.
- A panic immediately before parameter publication leaves the store unavailable.
  Initialization and retry throw rather than marking the node initialized.

By default, tests use SDK parameter fixtures. To repeat with production files,
pass `panic.test.params`, `panic.test.spendHash`, and `panic.test.outputHash`.
These are trusted test configuration, not values supplied by a request.

Local validation on macOS x86_64 / JDK 8: 38 Java tests passed with the
instrumented release library, all 3 panic scenarios passed with production
parameters, and 35 tests passed with the uninstrumented release JNI. The ordinary
Rust library has no injection export. Both CMake configurations generate
successfully; generated build/install rules separate the test artifact and omit
its installation. JNI was compiled directly against the release Rust static
library and the existing libsodium archive for these local runs.

## Release integration

Rebuild without `ZKSNARK_PANIC_TESTS`, verify injection symbols are absent, rerun
normal Java tests, then regenerate all four packaged macOS/Linux x86_64/aarch64
libraries. Update java-tron's SDK dependency and check its actual loaded artifact.
The source PR does not replace bundled binaries. Combine the independent
randomness/Merkle/verification fixes in the final Rust pin and resolve overlapping
entry points inside the ordinary Rust implementation, retaining the capture layer.

The boundary is for unwinding Rust panics. It does not recover from memory
corruption, segmentation faults, OOM aborts, or fatal panic hooks.
