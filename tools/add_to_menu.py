#!/usr/bin/env python3
# Adds POOM BOX to the POOM's menu (under THE GAMER). Safe to run more than once, and works
# whether or not other apps (like PolterPoom) were added before it.
import sys

path = sys.argv[1] if len(sys.argv) > 1 else "applications/poom_menu/src/poom_menu.c"
src = open(path, encoding="utf-8").read()
if "menu_poombox_show" in src:
    print("POOM BOX is already in the menu")
    sys.exit(0)

def insert_after(text, anchor, add):
    i = text.find(anchor)
    if i < 0:
        sys.exit("could not find: " + anchor.strip())
    i += len(anchor)
    return text[:i] + add + text[i:]

def insert_before(text, anchor, add):
    i = text.find(anchor)
    if i < 0:
        sys.exit("could not find: " + anchor.strip())
    return text[:i] + add + text[i:]

src = insert_after(src, '#include "menu_imu_monitor.h"\n', '#include "menu_poombox.h"\n')
src = insert_before(src, "static const poom_menu_item_t s_apps_beast[] = {",
    "/**\n"
    " * @brief Internal helper for `action_poombox`.\n"
    " *\n"
    " * @return void\n"
    " */\n"
    "static void action_poombox_(void)\n"
    "{\n"
    "    detach_menu_();\n"
    "    vTaskDelay(pdMS_TO_TICKS(180U));\n"
    "    menu_poombox_show();\n"
    "}\n\n")
src = insert_after(src, "static const poom_menu_item_t s_apps_gamer[] = {\n",
    '    {"POOM BOX", action_poombox_},\n')
open(path, "w", encoding="utf-8").write(src)
print("POOM BOX added to the menu (THE GAMER)")
