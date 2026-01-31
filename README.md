# Zalculator

Simple Qt-based calculator using the provided UI (`mainmenu.ui`).

Build (Linux):

```bash
mkdir build && cd build
cmake ..
cmake --build .
./Zalculator
```

Features implemented:

- Numeric buttons append digits
- Decimal point handling
- Clear (C) and Backspace (<-)
- Toggle sign (+/-)
- Percent (%): converts a number to its percent (50% -> 0.5). Works when appended to numbers like `50%`.
- Evaluate (`=`) and Enter key: supports + - \* / and parentheses

Notes:

- The UI file and generated `ui_mainmenu.h` are used as-is.
- If you want operator buttons added to the UI (visual +, -, \*, /), I can update `mainmenu.ui` and regenerate the header.
