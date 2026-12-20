# Third-party materials

ASMNIST's own source code is licensed under the [MIT License](LICENSE). The following materials are **not** covered by that license.

| Material | Where it is used | In this repository | In the Windows release |
| --- | --- | --- | --- |
| **MNIST** handwritten digits by Yann LeCun, Corinna Cortes and Christopher J. C. Burges | Training and test data in `data/`, and example digits in the screenshots | No (download it yourself; see README) | Yes, converted to headerless byte arrays |
| **Irvine32** library by Kip R. Irvine | `WriteString` / `Crlf` for command-line output | No (`lib/` is empty) | Statically linked into `ASMNIST.exe` only, and the `.lib` is not shipped |
| **Microsoft Macro Assembler, MSVC and Windows SDK** | Windows build toolchain | No | No |
| **Wine** and **Zig** | macOS cross-build workflow only | No | No |

- MNIST originals are available from the [CVDF mirror](https://github.com/cvdfoundation/mnist). Please cite the original authors when you use the data.
- Get Irvine32 from your course or [asmirvine.com](https://asmirvine.com/).
- UI sounds are synthesized at runtime in `src/ui/audio.h`. If an optional `local-audio/` folder exists beside the executable, the app plays those files instead. That folder is a local customization and is not part of the repository or the release.
