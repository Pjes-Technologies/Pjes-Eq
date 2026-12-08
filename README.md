# PJES PRO EQ

PJES PRO EQ is a JUCE-based VST3/AU equalizer plugin with eight parametric bands,
pre/post spectrum analysis, presets, A/B comparison, undo/redo, input/output metering,
resonance suppression, and de-essing.

## Requirements

- CMake 3.22 or newer
- A C++17 compiler
- macOS or Windows
- VST3 SDK headers are provided by JUCE when building the VST3 format

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The macOS build produces AU and VST3 bundles. The Windows build produces a VST3 bundle.

## Presets

Factory presets are included in the plugin. User presets are stored under the operating
system's application-data directory in `PJES Technologies/PJES PRO EQ/Presets`.
Presets use the `.pjespreset` extension and are managed through the plugin's preset selector.

## Development

Run a clean build from the repository root before submitting changes:

```sh
cmake -S . -B build-test -DCMAKE_BUILD_TYPE=Release
cmake --build build-test --config Release
ctest --test-dir build-test -R PjesProEq_DspTests --output-on-failure
```
