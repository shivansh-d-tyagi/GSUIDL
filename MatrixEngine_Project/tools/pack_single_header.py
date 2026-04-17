import os
import re

out_dir = "dist/MatrixEngine"

os.makedirs(out_dir, exist_ok=True)

files = []

for root, dirs, fs in os.walk("include"):
    for f in fs:
        if f.endswith(".h"):
            files.append(os.path.join(root, f))

for root, dirs, fs in os.walk("src"):
    for f in fs:
        if f.endswith(".cpp"):
            files.append(os.path.join(root, f))

code = ""

for f in files:
    txt = open(
        f,
        encoding="utf-8",
        errors="ignore").read()

    txt = re.sub(
        r'#include\\s+".*?"',
        '',
        txt)

    code += "\n// " + f + "\n"
    code += txt

open(
    out_dir + "/MatrixEngine.h",
    "w",
    encoding="utf-8"
).write(
    "#pragma once\n"
    + code
)

print("Single header created")
