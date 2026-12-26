# Kate Notebook

An experimental C++ project aiming to bring Jupyter Notebook (`.ipynb`) support to KDE Kate.

The goal is to make notebook files work naturally within Kate while keeping regular source files unaffected.

This project is an independent implementation, developed from scratch. Similar projects or extensions may already exist.

This is a personal learning project, developed with the help of AI assistants (ChatGPT and Claude).

## Current Status

Working:

- Kate plugin that opens `.ipynb` files in their own notebook tab
- Code cells with Python syntax highlighting, using Kate's own editor
- Markdown cells and text outputs
- Notebook tab updates when the file is saved
- Notebook parsing and serialization with Catch2 tests

Not yet supported:

- Editing cells in the notebook tab
- Running cells
- Images and HTML outputs
- Syntax highlighting for languages other than Python

## Built With

- C++20
- Qt 6
- KDE Frameworks 6 (KTextEditor, KCoreAddons)
- CMake
- Catch2

## Try It

Build the project:

```bash
cmake -S . -B build
cmake --build build
```

Close all Kate windows and start Kate with the plugin:

```bash
QT_PLUGIN_PATH=$PWD/build/plugins kate examples/example.ipynb
```

Then enable **Kate Notebook** in Kate's plugin settings.

**Work in progress.**
