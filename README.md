<h1 align="center">
    PocketJSON
</h1>

<p align="center">
    <b>Small, fast & portable<br>JSON reading & writing, in a single C header</b>
    <br><br>
    <img src="https://img.shields.io/github/license/pocket-libs/pocket-json?style=for-the-badge">
    <img src="https://img.shields.io/badge/language-C-6489E2.svg?style=for-the-badge" alt="Language"/>
    <a href="https://github.com/pocket-libs/pocket-json/actions/workflows/ci.yml" style="text-decoration: none; display: inline-block;"><img src="https://img.shields.io/github/actions/workflow/status/pocket-libs/pocket-json/ci.yml?branch=main&label=tests&style=for-the-badge" alt="Tests"/></a>
</p>

---

<!--ts-->

* [What does this library do?](#what-does-this-library-do)
* [How do I use it?](#how-do-i-use-it)
    * [Reading](#reading)
    * [Writing](#writing)
    * [Options](#options)
* [What's in it?](#whats-in-it)
* [How fast is it?](#how-fast-is-it)
* [Testing](#testing)
* [Limitations](#limitations)
* [License](#license)

<!--te-->

---

### What does this library do?

It reads JSON into a compact document you can walk, and writes JSON - on one line, or indented - from your own data or from a document. No dependencies: one header file you drop into your project, in C99 (it compiles as C++ too).

Numbers are read and written exactly: every double reads back to the very same bits, written with the fewest digits that do it (Schubfach), and read correctly rounded (Clinger's fast path, Eisel-Lemire - and big-decimal arithmetic for the rare cases those can't settle). Integers too big for 64 bits are kept, digit by digit.

It also reads - and writes - JSON exactly as Nim's `std/json` does (the one Arturo uses): comments, trailing commas, the same pretty-printing, the same floats, the same escapes. Byte for byte.

### How do I use it?

Include it, and define `PJ_IMPLEMENTATION` in exactly one `.c` file (or just compile `pocketjson.c`). From Nim: `{.compile: "pocketjson.c".}` & a few `importc`s.

#### Reading

```c
#define PJ_IMPLEMENTATION
#include "pocketjson.h"

pj_error err;
pj_doc *doc = pj_parse(text, len, PJ_LENIENT, &err);
if (!doc) {
    printf("%s, at line %zu, column %zu\n", err.msg, err.line, err.column);
    return;
}
const pj_node *root = pj_root(doc);

/* by key, by index */
const pj_node *name = pj_get(root, "name", (size_t)-1);
if (pj_type_of(name) == PJ_STRING) printf("%s\n", pj_str(name, NULL));

/* or everything in it: an object's members are key, value, key, value... */
for (const pj_node *k = pj_child(root); k; k = pj_next(pj_next(k))) {
    const pj_node *v = pj_next(k);
    ...
}
pj_free(doc);
```

| type | what's in it |
|---|---|
| `PJ_NULL`, `PJ_TRUE`, `PJ_FALSE` | `pj_bool` |
| `PJ_INT` | `pj_int` (an `int64_t`) |
| `PJ_BIGINT` | an integer that doesn't fit: its digits, as written - `pj_str` |
| `PJ_FLOAT` | `pj_float` |
| `PJ_STRING` | `pj_str` (unescaped UTF-8, NUL-terminated - & its length) |
| `PJ_ARRAY` | `pj_len` items: `pj_child`, then `pj_next` - or `pj_at` |
| `PJ_OBJECT` | `pj_len` members: `pj_child` (a key), `pj_next` (its value)... - or `pj_get` |

The document keeps its own copy of the text; with `pj_parse_insitu`, it's parsed right in your buffer instead (no copy - strings are unescaped in place; the byte right after it must be yours, too).

#### Writing

```c
pj_writer w;
pj_writer_init(&w, 4, 0);           /* indent: 0 - all on one line */
pj_begin_object(&w);
    pj_key(&w, "name", 4);  pj_string(&w, "Ann", 3);
    pj_key(&w, "scores", 6);
    pj_begin_array(&w);
        pj_int64(&w, 42);
        pj_double(&w, 3.14159);
    pj_end_array(&w);
pj_end_object(&w);
size_t len;
char *json = pj_writer_finish(&w, &len);    /* malloc'ed: free() it */
```

...or a whole document (or part of it): `pj_write_node(&w, node)`.

#### Options

Reading (or'ed together):

| | |
|---|---|
| `PJ_STRICT` | RFC 8259, nothing more |
| `PJ_COMMENTS` | `// ...` & `/* ... */` |
| `PJ_TRAILING_COMMAS` | `[1, 2,]`, `{"a": 1,}` |
| `PJ_CONTROL_CHARS` | raw tabs, newlines... inside strings |
| `PJ_LENIENT` | all of the above - as Nim's `std/json` |

Writing (or'ed together):

| | |
|---|---|
| `PJ_W_JS_FLOATS` | floats as JavaScript writes them (`1e21`, `1`) - otherwise, as Nim does (`1e+21`, `1.0`) |
| `PJ_W_ASCII` | anything past ASCII, as `\uXXXX` |
| `PJ_W_SLASH` | `/` as `\/` |

At compile time: `PJ_STATIC` (everything `static`), `PJ_PORTABLE` (no intrinsics, no `__int128`), `PJ_MALLOC`/`PJ_REALLOC`/`PJ_FREE`, `PJ_MAX_DEPTH` (default: 1024), `PJ_WRITER_DEPTH` (default: 1025: as deep as that).

### What's in it?

- **The document:** a flat array of 16-byte nodes, in the order they're written - an array's (or object's) children right after it, and each container knowing how many nodes it spans: walking is just moving forward, skipping a whole container is one addition. One allocation for the nodes, one for the text.
- **Strings:** found 8 bytes at a time (SWAR); unescaped in place only when there's something to unescape. Surrogate pairs become one code point.
- **Numbers:** syntax and value read in one pass; integers straight into an `int64_t`; doubles as above - correctly rounded, always.
- **Writing:** the shortest round-trip representation of every double (Schubfach, with a 128-bit table); escaping 8 bytes at a time.
- **Errors:** what's wrong, and where - offset, line & column.

### How fast is it?

Against Nim's `std/json` (`-d:danger`), on an x86-64 Mac:

| document | | PocketJSON | Nim std/json | |
|---|---|---:|---:|---:|
| records (7.6 MB: strings, ints - as twitter.json) | read | 544 MB/s | 87 MB/s | **6.3x** |
| | write | 460 MB/s | 130 MB/s | **3.5x** |
| | pretty | 379 MB/s | 105 MB/s | **3.6x** |
| numbers (11.4 MB: coordinates - as canada.json) | read | 344 MB/s | 58 MB/s | **5.9x** |
| | write | 227 MB/s | 111 MB/s | **2x** |
| | pretty | 155 MB/s | 69 MB/s | **2.2x** |
| mixed (17.1 MB: a bit of everything) | read | 223 MB/s | 43 MB/s | **5.2x** |
| | write | 220 MB/s | 97 MB/s | **2.3x** |
| | pretty | 161 MB/s | 59 MB/s | **2.7x** |

To see for yourself: `python3 tools/gen_bench.py <dir>`, then `make bench FILES="<dir>/*.json"`.

### Testing

```sh
make test               # everything below
                        #   api:     what's valid & what's not, the whole API, writing (ASan + UBSan)
                        #   cxx:     the same, built as C++
                        #   numbers: doubles written & read back - bit for bit, with as few digits as it
                        #            takes (checked by brute force) - & decimal text read (vs strtod)
make test-portable      # the numbers, in pure C99 (PJ_PORTABLE), under ASan + UBSan
make bench FILES="..."  # reading & writing speed (python3 tools/gen_bench.py <dir> makes some documents)
make tables             # the header's tables (powers of 10 & 5), generated again
```

Every push is tested on Linux (amd64 & arm64, GCC & Clang), macOS (arm64 & Intel), Windows (MinGW, and MSVC on amd64 & arm64) and 32-bit Linux. `tools/gen_json.py` makes random documents, to check against other implementations: written back, every one of them is byte for byte what Nim's `std/json` writes.

### Limitations

- The whole document is read into memory: there's no streaming (SAX-style) reader
- Documents are read-only: to change one, write a new one (`pj_write_node` takes any part of a tree)
- UTF-8 isn't validated: invalid bytes in strings are kept as they are, and an escaped lone surrogate (`"\ud800"`) becomes its 3-byte encoding (WTF-8) - as Nim's `std/json` does
- Strings, arrays & objects: up to 4 GB / 2³² items each
- Integers that don't fit in 64 bits are kept as their digits (`PJ_BIGINT`): turning them into numbers is up to you (e.g. with [PocketBignum](https://github.com/pocket-libs/pocket-bignum))
- No JSON Pointer, JSON Path or schemas

> [!IMPORTANT]
> For anything else, have a look at the [open issues](https://github.com/pocket-libs/pocket-json/issues) - or open a new one!

---

### License

MIT License
Copyright (c) 2026 Yanis Zafirópulos

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to
deal in the Software without restriction, including without limitation the
rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
sell copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
IN THE SOFTWARE.
