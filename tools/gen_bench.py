#!/usr/bin/env python3
# tools/gen_bench.py <dir>: documents to benchmark with - numbers (as canada.json),
# records with strings (as twitter.json) & a bit of everything
import json, random, sys, os
random.seed(42)
out = sys.argv[1]
# floats: coordinates
coords = [[[round(random.uniform(-180, 180), random.randint(6, 15)), round(random.uniform(-90, 90), random.randint(6, 15))]
           for _ in range(random.randint(50, 400))] for _ in range(1500)]
json.dump({"type": "FeatureCollection", "features": [{"type": "Polygon", "coordinates": coords}]}, open(os.path.join(out, "numbers.json"), "w"))
# records: strings, some escapes & non-ASCII, ints, bools, nesting
words = "the quick brown fox jumps over lazy dog Καλημέρα κόσμε 日本語 😀 \"quoted\" back\\slash tab\t new\nline".split(" ")
def text(n): return " ".join(random.choice(words) for _ in range(n))
recs = [{"id": random.randint(10**17, 10**18), "id_str": str(random.randint(10**17, 10**18)), "text": text(random.randint(5, 30)),
         "user": {"name": text(2), "screen_name": text(1), "followers_count": random.randint(0, 10**6), "verified": random.random() < 0.1,
                  "description": text(random.randint(0, 20)), "lang": "en"},
         "entities": {"hashtags": [text(1) for _ in range(random.randint(0, 4))], "urls": []},
         "retweet_count": random.randint(0, 1000), "favorited": False, "coordinates": None} for _ in range(12000)]
json.dump({"statuses": recs}, open(os.path.join(out, "records.json"), "w"), ensure_ascii=False, indent=1)
# mixed
os.system("%s %s 7 30000 > %s" % (sys.executable, os.path.join(os.path.dirname(__file__), "gen_json.py"), os.path.join(out, "mixed.json")))
