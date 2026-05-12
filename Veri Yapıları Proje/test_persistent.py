import subprocess
import time
import os

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
EXE_PATH = os.path.join(BASE_DIR, "flash_sale.exe")

MSYS2_BIN = r"C:\msys64\mingw64\bin"
if os.path.isdir(MSYS2_BIN) and MSYS2_BIN not in os.environ.get("PATH", ""):
    os.environ["PATH"] = MSYS2_BIN + os.pathsep + os.environ.get("PATH", "")

proc = subprocess.Popen(
    [EXE_PATH],
    stdin=subprocess.PIPE,
    stdout=subprocess.PIPE,
    cwd=BASE_DIR
)

def read_until_prompt():
    out = bytearray()
    target = b"Secim: "
    while True:
        char = proc.stdout.read(1)
        if not char:
            break
        out.extend(char)
        if out.endswith(target):
            break
    return out.decode('utf-8', errors='replace')

print("Starting...")
out1 = read_until_prompt()
print("First output captured.")

proc.stdin.write(b"4\n1\n101\n20\n60\n")
proc.stdin.flush()
print("Sent campaign add command.")

out2 = read_until_prompt()
print("Second output:", out2)

proc.stdin.write(b"0\n")
proc.stdin.flush()
proc.wait()
print("Done.")
