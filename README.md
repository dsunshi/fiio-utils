<div align="center">

# Fiio Tools
##### “If I have seen further it is by standing on the shoulders of giants”
<br />
</div>

## Getting Started

This project aims to provide tools that will allow users to create their own firmware for the Fiio X5 II.

*Current Status / Capabilities*
 - [x] Checksum validation of `.fw` files
 - [x] Unpack decoded firmware
 - [x] Flash modified `sys.bin`
 - [ ] Ability to create a valid `.fw` file from a custom `sys.bin`
 - [ ] Usability

## Build Environment

The only tested compiler to generate a custom `sys.bin` is the igenic-mips-gcc4.12, available: 
 - GitHub: [OpenNoh/ingenic-mipseltools-gcc412-glibc261](https://github.com/OpenNoah/ingenic-mipseltools-gcc412-glibc261)
 - GitHub: [retrofw](https://github.com/retrofw/kernel/releases)

### Examples

#### unpack
Currently the only supported feature is to unpack a `.fw` file:
```bash
fiio-util unpack FILE.fw OUT/
```
This will unpack all of the `.fw` file contents into `OUT/`. (any subdirectories are created automatically).
`sys.bin` is also automatically decoded when saving to the `OUT/` folder.

*Note*: Before unpacking `unpack` will check:
1. String "SFHI" is present in the initial bytes of the `.fw` file
2. The string "x5ii" is also present
3. The checksum of the `.fw` file is valid

## Building

### Prerequisites
1. `gcc`
2. `make`

Currently development only supports GNU/Linux. To build the software, run `make` from the root of the project directory.
```bash
make
```

This should generate the executable `fiio-util` in the `out/` folder. You can also install `fiio-util`:
```bash
sudo make install
```

## Checksum

The checksum included in the `.fw` file is a modified version of CRC-16 with a polynomial of `0x1021`.
Normally intermediate calculations are truncated to 16-bits. In this version a 32-bit variable is used to retain 'overflow'.

This has been tested with the following firmware versions:

| Version | Checksum   |
|---------|------------|
| 1.2     | 0x22570A12 |
| 2.0     | 0xCBD79C9A |
| 2.1     | 0xFD759C32 |

## XOR encoding/decoding

The actual firmware is saved in the `.fw` file under the path/file name: "sys.bin".
This files has been encoded with a repeating pattern that is XOR'd with the original data.

This creates something similar to a XOR swap:

```txt
ENCODED.bin XOR key -> DECODED.bin
DECODED.bin XOR key -> ENCODED.bin
```

### Key Details

The actual 'key' used to encode and decode `sys.bin` is a 172 byte array of the LSB of prime numbers less than 1024.
*Note:* There are 172 primes below 1024.

## `.fw` File Format

### File table

Here is an overview of the discovered `.fw` features:

| Offset       | Contents                                           |
|--------------|----------------------------------------------------|
| 0x000        | "SFHI"                                             |
| 0x01c        | Number of files (4 bytes)                          |
| 0x030        | Model, e.g. "x5ii"                                 |
| 0x800        | File table: 64 bytes per file                      |
| ...          | File data. Each file starts on a 512-byte boundary |
| Last 4 bytes | Checksum (see section above)                       |

#### Entries

| Offset | Size | Contents                                                         |
|--------|------|------------------------------------------------------------------|
| 0x00   | 56   | File name and path, padded with zeros, using `\` between folders |
| 0x38   | 4    | Start position in 512-byte sectors                               |
| 0x3c   | 4    | Size in bytes                                                    |

## How?

The quick and dirty summary is:

1. The input `.fw` file is not encrypted itself since names like "sys.bin" appear in plain-text
2. `sys.bin` itself was unlikely to be encrypted since it contained repeated blocks of information (cryptography no-no)
3. The repeating numbers where regularly (and predominantly) prime numbers

*Note:* This is the main issue with the XOR encoding since any zeros reveal the key byte directly since: (k XOR 0 = k)

4. Trying XOR with prime numbers on the first bytes of `sys.bin` revealed valid MIPS instructions:
```asm
lui   ra,    0x8000
addiu ra, ra 0x1000
```

# License

Licensed under either of

- Unlicense ([UNLICENSE](UNLICENSE) or
  https://unlicense.org/)
- MIT license ([LICENSE-MIT](LICENSE-MIT) or
  https://opensource.org/licenses/MIT)

at your option.
