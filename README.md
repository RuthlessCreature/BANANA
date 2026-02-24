# BananaFlow

Minimal cross-platform C++ node editor (Qt Widgets) with a lightweight graph engine, plugin modules, logging, save/load, and a local license check.

## Build

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.6.0/msvc2019_64"
cmake --build build --config Release
```

The executable will be in `build/src/` and plugins will be copied to `build/src/plugins/` after build.

## License

Generate a license for the current machine:

```bash
./build/tools/license_gen 2026-12-31 ./license.lic
```

Copy `license.lic` next to the executable. Without a valid license, the app runs in read-only demo mode.

## Notes

- Drag modules from the toolbox onto the canvas.
- Right-click a node to run once or run x10.
- Select multiple nodes and use Edit → Group as Subgraph to create a reusable subgraph node.
