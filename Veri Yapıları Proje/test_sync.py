import subprocess
import os

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
EXE_PATH = os.path.join(BASE_DIR, "flash_sale.exe")

proc = subprocess.Popen(
    [EXE_PATH],
    stdin=subprocess.PIPE,
    stdout=subprocess.PIPE,
    stderr=subprocess.PIPE,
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

# 1. Read initial menu
print("Initial menu:")
print(read_until_prompt())

# 2. Send 12 and 2
print("Sending 12 and 2...")
proc.stdin.write(b"12\n2\n")
proc.stdin.flush()

out1 = read_until_prompt()
print("First read:")
print(repr(out1))

out2 = read_until_prompt()
print("Second read:")
print(repr(out2))

# 3. Send 11
print("Sending 11...")
proc.stdin.write(b"11\n")
proc.stdin.flush()

out3 = read_until_prompt()
print("Third read:")
print(repr(out3))
