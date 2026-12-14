from pathlib import Path
root = Path(__file__).resolve().parent
html = (root / "dashboard.html").read_text(encoding="utf-8")
(root / "include" / "interface.h").write_text(
    '#pragma once\n#include <Arduino.h>\n\n'
    'const char ROBOT_UI[] PROGMEM = R"ROBOT_UI_PAGE(\n'
    + html + '\n)ROBOT_UI_PAGE";\n', encoding="utf-8")
print("Updated include/interface.h")
