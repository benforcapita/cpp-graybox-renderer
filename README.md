# graybox

Task 1 provides the build and environment checks for the C++17 previs CLI.
Rendering is not implemented yet.

From a Git checkout on macOS or Linux, use Make and a C++17 `g++` driver
(Apple Clang on macOS). No third-party C++ libraries are required.

```sh
make
./graybox --version
./graybox doctor
make test
```

`--version` prints the commit at build time. `doctor` checks the compiler
used to build the binary, current directory write access, and FFmpeg on
`PATH`. It exits 0 if FFmpeg lists the `libx264` encoder, or 6 otherwise.
FFmpeg is not needed to compile or run the isolated CLI tests.
