# libzksnark
a zksnark jni library

# Pull source
```
$ git clone git@github.com:tronprotocol/zksnark-java-sdk.git --recursive
```
OR
```
$ git clone git@github.com:tronprotocol/zksnark-java-sdk.git
$ git submodule update --init --recursive
```

# Required

    cmake (version >= 3.10.2)

    cargo

    libtool

    automake

    mvn

    jdk8(need JAVA_HOME set)

# for m1
```shell
 cd cpp && mkdir build && cd build
 CC=cc cmake ..
 make 
```

## Checked ZIP32 child derivation

Use `librustzcashZip32XskDeriveChecked` to derive a child from a 169-byte extended spending key. The method returns false for an invalid parent or buffer size and leaves the output unchanged. The existing void wrapper throws `IllegalArgumentException` on rejection.
