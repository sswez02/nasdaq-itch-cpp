# nasdaq-itch-cpp

A NASDAQ TotalView-ITCH 5.0 feed handler written in modern C++. Reconstructs
per-symbol price-level order books from raw exchange messages.
## Build

Requires CMake 3.20+ and a C++20 compiler.

```bash
cmake -S . -B build
cmake --build build -j
```
