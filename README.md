
## how to build it

You need cmake and a C compiler

```sh
cmake -G Ninja -B build -S .
cmake --build build
```

Binary in `build/SCEND.exe` or `cmake-build-debug` if in Clion 

## how to use it

```
crypto <algo> -e <plaintext> -k <key> -o <output>      # encrypt
crypto <algo> -d <enc_file>  -k <key> -o <decrypted>   # decrypt
crypto rsa    -g <key_file> [-b <bits>]                # gen rsa keys (1024+)
```

Algos: `tea`, `salsa`, `rsa`.

## examples

TEA round trip:
```sh
./build/crypto.exe tea -e hoppers.mkv -k keys/tea.txt -o enc.bin
./build/crypto.exe tea -d enc.bin -k keys/tea.txt -o decrypted.mkv
```

Salsa round trip:
```sh
./build/crypto.exe salsa -e hoppers.mkv -k keys/salsa.txt -o enc.bin
./build/crypto.exe salsa -d enc.bin -k keys/salsa.txt -o decrypted.mkv
```

RSA (gotta gen a key first):
```sh
./build/crypto.exe rsa -g keys/rsa.bin -b 1024
./build/crypto.exe rsa -e somefile.pdf -k keys/rsa.bin -o enc.bin
./build/crypto.exe rsa -d enc.bin -k keys/rsa.bin -o decrypted.pdf
```

## key files

- TEA **16 bytes** in the key file
- Salsa **32 bytes**
- RSA generates its own with `-g`

key gen ex
```sh
head -c 32 /dev/urandom > keys/salsa.txt
```