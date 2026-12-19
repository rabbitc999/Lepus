# Library containers and asset inspection

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../44-library-packages.md)
<!-- END LANGUAGE NAVIGATION -->

`.lepuslib` stores an interface, target artifacts and dependency identities in one file. Use `lepus lib template` to generate a manifest, `pack` to archive existing artifacts, and `inspect` to verify their format and report their metadata. Ordinary Lepus imports load `.lep` source. To link native code, provide the object or archive directly to the linker and declare the native entry in source.

## Creating and inspecting a container

Prepare `public.lep` and an existing native archive. An interface may declare a C symbol supplied by the final link:

```lepus
module example::math;
@Native("C", "@link", "add")
fn add(int64 a, int64 b) -> int64 ;
```

For Windows x64, with an existing `build` directory:

```sh
lepus ar build/add.obj --out build/libmath.a
lepus lib template --module example::math --package-version 1.2.3 --target windows-x64 --license Apache-2.0 --out build/math.manifest.json
lepus lib pack --manifest build/math.manifest.json --entry "interface:interface/main.lep=public.lep" --entry "archive:native/x86_64-w64-windows-gnu/library.a=build/libmath.a" --out build/math.lepuslib
lepus lib inspect build/math.lepuslib --module example::math --package-version 1.2.3 --target windows-x64
```

Without `--out`, `template` prints canonical single-line JSON. The manifest uses the canonical target triple; its implementation name matches the archive entry above. `pack` reads that canonical manifest. Field order, set ordering and JSON encoding are part of the format; trailing CR/LF is allowed in the manifest input file. Each asset argument is `KIND:NAME=FILE`, keeping its container identity separate from its actual input path. Repeated assets are serialized in name order.

`inspect` reports the whole-package SHA-256, manifest and each entry's name, kind, length and payload SHA-256. It does not print source or binary payloads. `--module` and `--package-version` check expected identity; `--target`/`--cpu` check native selection. Inspection without a target can examine cross-target packages. Successful inspection does not establish execution on that target.

## Independent compatibility fields

| Information | Check |
| --- | --- |
| Container format | Currently 1; other formats are rejected |
| Interface format, language ABI, runtime ABI | Recorded independently, currently each 1 |
| Compiler version | Must exactly match `VERSION`; older assets are not silently loaded |
| Module and package version | Full module identity and exact package version; dependencies also pin the whole-package SHA-256 |
| Target triple | Canonical Windows x64, Linux x64 or Linux ARM64 triple; at most one implementation per target |
| Object format, width, endian, layout | Matching COFF/ELF, currently 64-bit little endian, and the registered target runtime's data layout |
| CPU/features | Default-CPU implementations may serve the same architecture; specialized CPUs must match, and unmet required features are rejected |
| Native calling convention | The manifest records the native ABI separately from the interface and runtime versions. Templates declare `c-v1`. |
| Bitcode | An optional independent asset records its exact LLVM version; native selection does not treat it as a machine object |
| Ignorable extensions | Only under `extensions`; unknown semantic fields, required capabilities and reserved flags are rejected |

Repeated `--dependency "MODULE=VERSION#SHA256"` pins dependencies. `--system-library NAME` records link libraries; `--runtime-library NAME` records application dynamic libraries. Format checks validate these declarations; the consuming build resolves dependency files and prepares final deployment.

`--license` records the license name. `--license-asset legal/LICENSE.txt` names an in-package license, supplied during packing as `--entry "license:legal/LICENSE.txt=LICENSE"`. Multiple licenses and attribution files are supported. Compiler tooling, static link inputs and application dynamic libraries are separate concerns; embedding LLVM in the producer does not make LLVM DLLs an application dependency.

## Binary encoding

Integers use explicit little-endian encoding; C++ structures, pointers and `size_t` are never written directly. Digests are 32 raw bytes. SHA-256 follows [NIST FIPS 180-4](https://csrc.nist.gov/pubs/fips/180-4/final). Digests check content changes; origin authentication requires separate signatures or a trusted distribution channel.

| Header offset | Width | Meaning |
| --- | --- | --- |
| 0 | 8 | ASCII `LEPUSLIB1\r\n` |
| 8 | 4 | Container version 1 |
| 12 | 4 | Entry count |
| 16 | 8 | Canonical manifest byte length |
| 24 | 32 | Manifest SHA-256 |
| 56 | Manifest length | Canonical UTF-8 JSON without BOM |

Entries follow sequentially: `u16 name length`, `u16 kind`, `u32 flags`, `u64 payload length`, `32-byte record digest`, `name`, `payload`. The record digest covers the 16-byte metadata, name and complete payload. Changes to names, kinds and lengths are therefore checked as well. There is no padding or implicit host alignment. Names must be strictly increasing; duplicate names, parent/empty path segments and unregistered trailing data are rejected.

| Kind | Payload |
| --- | --- |
| 1 | Language interface |
| 2 | Uninstantiated templates |
| 3/4 | Native object/self-contained archive |
| 5/6 | Bitcode/independent bytecode |
| 7/8 | Explicit source/license and attribution |
| 9 | Unit data and layout assets |

Flag bit 0 permits an unknown kind to be ignored; other bits are reserved. Referenced interfaces, implementations and licenses must exist with the right kinds. Bitcode/bytecode tags identify container payloads: successful inspection does not establish verification by their execution backends. `source` merely records an explicit source asset; native target selection does not automatically fall back to it.

Budgets are 256 MiB per package, 1 MiB per manifest, 4096 entries and 240 bytes per entry name. Text entries are limited to 32 MiB and reject NUL. There are at most 64 targets and 1024 dependencies/items in each string collection. Declared lengths are checked against actual remaining file bytes before allocation. These bound encoded data and payloads, not total compiler process memory.

Native headers and archive-member bounds are inspected on the same owned bytes whose digests were checked, without reopening a package to decide implementation identity. The applicable toolchain and interoperability contract still validate symbol indexes, sections, relocations and actual native signatures. Thin archives, nested archives and wrong architectures are rejected.

## Failure handling and reproduction

Packages are written in an isolated workspace under root `tmp/` and published only after validation. Failures preserve existing output. CLI packing cannot overwrite its manifest or input assets. Failed reading does not publish partial state. Digest, version, target and required-capability errors never silently select another implementation.

```sh
python tests/lepus_digest.py
python tests/lepus_library_package.py --lepus PATH
python tests/lepus_library_package.py --lepus STATIC_PATH --other-lepus EXTERNAL_PATH
```

Tests independently decode the public format and compare digests with `hashlib`. They cover chunk/padding boundaries, canonical encoding, corruption, budgets, optional entries, three-target selection and transactional publication. A restored archive is linked and executed with the standalone linker. Cross-target generation/format checks and host execution are recorded separately.
