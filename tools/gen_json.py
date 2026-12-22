#!/usr/bin/env python3
# tools/gen_json.py <seed> [size]: a random JSON document (for comparing with other implementations)
import random, sys, json, struct
random.seed(int(sys.argv[1]))
size = int(sys.argv[2]) if len(sys.argv) > 2 else 200
CHARS = "abcxyz ABC019_-\"\\/\b\f\n\r\t\x01\x0b\x1f\x7féü€😀中"
def rstr():
    return "".join(random.choice(CHARS) for _ in range(random.randint(0, 12)))
def rnum():
    k = random.randint(0, 9)
    if k == 0: return random.randint(-10, 10)
    if k == 1: return random.randint(-2**63, 2**63 - 1)
    if k == 2: return random.choice([1, -1]) * random.randint(2**63, 10**30)
    if k == 3: return round(random.uniform(-1000, 1000), random.randint(0, 6))
    if k == 4:
        while True:
            d = struct.unpack('<d', struct.pack('<Q', random.getrandbits(64)))[0]
            if d == d and abs(d) != float('inf'): return d
    if k == 5: return random.choice([0.0, -0.0, 1e21, 1e-7, 1e-6, 1e17, 1e16, 123456789.0, 5e-324, 1.5e300])
    return random.uniform(-1e6, 1e6)
def rval(depth):
    k = random.randint(0, 9 if depth < 6 else 4)
    if k == 0: return None
    if k == 1: return random.choice([True, False])
    if k in (2, 3): return rnum()
    if k == 4: return rstr()
    if k in (5, 6, 7): return [rval(depth + 1) for _ in range(random.randint(0, 6))]
    return {rstr(): rval(depth + 1) for _ in range(random.randint(0, 6))}
doc = [rval(0) for _ in range(size)]
sys.stdout.write(json.dumps(doc, ensure_ascii=random.random() < 0.5, indent=random.choice([None, 2])))
