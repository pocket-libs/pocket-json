#!/usr/bin/env python3
# tools/build.py: pocketjson.h, from pocketjson.h.in - with the tables in it
import subprocess, sys, os
here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)
def gen(script):
    return subprocess.run([sys.executable, os.path.join(here, script)], capture_output=True, text=True, check=True).stdout.rstrip("\n")
src = open(os.path.join(root, "pocketjson.h.in")).read()
src = src.replace("@POW10@", gen("gen_pow10.py")).replace("@POW5@", gen("gen_pow5.py"))
open(os.path.join(root, "pocketjson.h"), "w").write(src)
