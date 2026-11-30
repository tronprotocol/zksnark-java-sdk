# Sapling sender validation

The pinned Rust output prover rejects an identity recipient public key and a
zero ephemeral secret. It returns the existing boolean false without changing
the caller's outputs or proving context. No JNI or Java signature changes.

The node must also reject an identity shared secret in its sender-side
NoteEncryption.encryptToRecipient method before deriving the encryption key.
That protects both native and TRC20 transaction builders even with SDK 1.0.0.
The shared key-agreement API, commitment calculation, historical note decryption
and on-chain proof verification retain their previous behavior.

## Regression

Build normal release JNI from the pinned Rust commit, then run:

```sh
mvn test -Dtest=NativeRecipientTest \
  -Drecipient.test.library=/absolute/path/to/rebuilt/libzksnarkjni.dylib
```

Use the actual library filename (.so on Linux). Without this property the test
skips, because packaged resources can predate the fix. No panic-injection test
feature is needed.

Tests initialize real parameters and first produce a valid output. They reject
both identity encodings, order-four points, malformed points and a zero secret,
preserve sentinel outputs, retry with the same nonempty context, and verify
both outputs and the final binding signature. Historical commitment and
key-agreement behavior is also checked.

For production parameters, additionally pass the existing fixture overrides
`panic.test.params`, `panic.test.spendHash`, and `panic.test.outputHash`.
This fixture loader is shared with the other native regression tests.

Before release, rebuild and validate all four platform libraries from the
combined fixes and verify the final JAR. Updating the Rust gitlink alone does
not replace the bundled native resources.
