<div align="center">

# 🔍 File Analyzer

**Drop in a file. See what it's made of.**

![C11](https://img.shields.io/badge/C-11-blue) ![WebAssembly](https://img.shields.io/badge/WebAssembly-654FF0) ![License](https://img.shields.io/badge/license-MIT-green)

### [🚀 Try the live demo](https://mrunali0204.github.io/file-analyzer-lib/)

</div>

A C library with a command-line tool and a website running the same engine through WebAssembly. Your files never leave your computer.

## ✨ Features

| | Feature | What you get | CLI | Web |
|---|---|---|:-:|:-:|
| 📊 | Statistics | Bytes, lines, words, line lengths | ✅ | ✅ |
| 🔤 | Text analysis | Letters, digits, spaces, special | ✅ | ✅ |
| 📈 | Frequency | Top words and characters | ✅ | ✅ |
| ⚖️ | Comparison | First byte that differs | ✅ | ✅ |
| 📤 | Export | TXT, CSV, JSON | ✅ | ✅ |
| 📚 | Multiple files | Several reports in one run | ✅ | ❌ |
| 🗺️ | Byte map | Inspect any of the first 2,560 bytes | ❌ | ✅ |

## 🧠 How it works

```mermaid
flowchart LR
    A[📄 Your file] --> B[⌨️ Command line]
    A --> C[🌐 Browser]
    C --> D[wasm_api.c]
    B --> E[⚙️ C library]
    D --> E
    E --> F[📊 Results]
```

### What happens in the browser

```mermaid
sequenceDiagram
    participant U as You
    participant J as JavaScript
    participant C as C engine (WASM)
    U->>J: Drop a file
    J->>C: malloc and copy the bytes
    C->>C: Count and sort
    C-->>J: JSON result
    J->>C: free memory
    J-->>U: Dashboard 🎉
```

## 🧩 Modules

| File | Job |
|---|---|
| `analyzer.c` | Loads files, counts lines and words, detects type |
| `text_analysis.c` | Character, word and line analysis |
| `file_info.c` | File names, comparison, multiple files |
| `report.c` | TXT, CSV and JSON output |
| `wasm_api.c` | Bridge between JavaScript and C |

## ⏱️ Complexity

| Operation | Time | Extra memory |
|---|---|---|
| Counting | O(n) | O(1) |
| Character frequency | O(n) | 256 counters |
| Word frequency | O(n) scan + O(w log w) sort | O(n + w) |
| File comparison | O(n) | Both files in memory |

*n = bytes, w = words*

## 🏃 Run it

| Goal | Windows command |
|---|---|
| Build, test, demo | `.\run.bat` |
| Analyze a file | `.\run.bat myfile.txt` |
| JSON or CSV | `.\run.bat --json myfile.txt` or `--csv` |
| Compare | `.\run.bat --compare a.txt b.txt` |
| Several files | `.\run.bat --multiple a.txt b.txt` |

Linux: `make`, then `./file-analyzer examples/sample.txt`. Tests: `make test`.

The website is built and published by GitHub Actions on every push to `main`.

## 🧪 Tests

| Case | Checked |
|---|---|
| Empty file, one line, many lines, no final newline | Line and word counts |
| Spaces, tabs, newlines, punctuation | Character classes |
| Binary and large (1 MB) input | Detection and size |
| Missing file | Error code |
| Same and different files | Comparison offset |

## 🗺️ Roadmap

- [ ] Unicode-aware word splitting
- [ ] Streaming for very large files
- [ ] Multiple files on the website

## 📜 License

MIT. See [LICENSE](LICENSE).
