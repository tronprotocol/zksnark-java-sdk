# Sapling proving admission

The pinned Rust library adds one shared bounded worker pool and process-wide
count/working-set admission for Spend/Output proving. Saturation returns the
existing boolean `false`; Java method signatures do not change. Arrays and the
proving context remain unchanged. Verification does not consume proving slots.

Startup environment, read once at the first proof call:

| Variable | Default | Range |
| --- | --- | --- |
| `TRON_SAPLING_MAX_PROOFS` | 2 | 1–8 |
| `TRON_SAPLING_MEMORY_BUDGET_MIB` | 256 | 128–4096 |
| `TRON_SAPLING_WORKER_THREADS` | 2 | 1–8 |

Spend reserves 256 MiB, Output 128 MiB. Defaults admit one Spend or two Outputs.
Reservations estimate proving working sets, excluding shared parameters and
other JVM/node memory. They are not RSS limits or an OOM recovery guarantee.
Invalid configuration throws `IllegalStateException` with a configuration error;
correct it and restart. Normal overload remains `false`, allowing the caller's
existing failure handling or a bounded retry policy. Native code has no admission
queue and retains reservations while background tasks finish after failure.

The new branch depends on SDK #23 / Rust #16 for panic containment and staged
state publication. It does not change Sprout or proof verification rules.

## Regression suite

Use the test-only native build described in `ffi-panic-boundary.md`:

```sh
git submodule update --init rust/librustzcash
cmake -S cpp -B cpp/build-resource-tests -DZKSNARK_PANIC_TESTS=ON
cmake --build cpp/build-resource-tests
mvn test -Dtest=NativeProvingResourcesTest \
  -Dresources.test.library=/absolute/path/to/test/libzksnarkjni.dylib
```

Use the actual built filename (`.so` on Linux). This artifact includes controlled
reservation handles in the existing test bridge and must never be packaged.
Without `resources.test.library` the suite skips. Each child sets its own fixed
budget settings, uses `-Xcheck:jni`, and has a timeout.

The four cases distinguish memory exhaustion from count exhaustion with spare
memory, preserve output sentinels and a nonempty proving context, retry the same
context to finish valid proofs/binding signatures, verify proofs while admission
is saturated, reject eight concurrent callers without native queuing, and reject
malformed configuration. Parameters default to SDK fixtures; override
`panic.test.params`, `panic.test.spendHash`, and `panic.test.outputHash` to use the
trusted production files and hashes (shared with the panic test fixture helper).

Before release, rebuild the combined fixes with test instrumentation disabled,
check the reserve/release/inject symbols are absent, test and package all four
platform libraries, then update java-tron's dependency. The PR does not replace
the currently bundled native resources.

Local validation on macOS x86_64 / JDK 8: 42 Java tests passed with the
instrumented release JNI, the four resource scenarios passed with production
parameters, and 35 Java tests passed with the normal release JNI. Normal Rust
and JNI artifacts contain no test reservation/injection symbols. Rust library
tests passed 26 cases; all 11 Bellman tests passed in release mode.
