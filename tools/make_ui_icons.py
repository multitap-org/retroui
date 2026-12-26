#!/usr/bin/env python3
# icons/actions/*.png and icons/interface/*.png in the source: ui_icons_list.h (the names) and ui_icons_list.cpp
# (the files' bytes). Run it in retroui's folder after changing a PNG:  python3 -I tools/make_ui_icons.py
import pathlib
import struct

SIDE = 128
NOTE = "// Made from icons/*/*.png by tools/make_ui_icons.py: change a PNG and run it again.\n"

actions = sorted(pathlib.Path("icons/actions").glob("*.png"))
interface = sorted(pathlib.Path("icons/interface").glob("*.png"))
files = actions + interface
assert actions and interface and len({f.stem for f in files}) == len(files), "a name twice, or no icons"

names = ["    none,\n", "    // The overlay's actions.\n"] + ["    %s,\n" % f.stem for f in actions]
names += ["    // The squares over the game and the menus' tabs.\n"] + ["    %s,\n" % f.stem for f in interface]
pathlib.Path("ui_icons_list.h").write_text(
    "#pragma once\n\n" + NOTE + "\n#include <cstdint>\n\nenum class UiIcon : uint16_t\n{\n" + "".join(names) + "};\n\n"
    "constexpr uint32_t UI_ICON_COUNT = %d;         // with `none`\n" % (len(files) + 1) +
    "constexpr uint32_t UI_ICON_ACTION_COUNT = %d;  // the actions', from 1 on\n" % len(actions))

source = [NOTE, '\n#include "ui_icons.h"\n']
for f in files:
    data = f.read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", data[16:24]) == (SIDE, SIDE), f
    source.append("\nstatic const uint8_t PNG_%s[] = {\n" % f.stem.upper())
    source += ["    " + ", ".join("0x%02X" % b for b in data[i:i + 24]) + ",\n" for i in range(0, len(data), 24)]
    source.append("};\n")
source.append('\nconst UiIconFile UI_ICON_FILES[UI_ICON_COUNT] = {\n    {"", nullptr, 0},\n')
source += ['    {"%s", PNG_%s, sizeof(PNG_%s)},\n' % (f.stem, f.stem.upper(), f.stem.upper()) for f in files]
source.append("};\n")
pathlib.Path("ui_icons_list.cpp").write_text("".join(source))
