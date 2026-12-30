# runtime/base: the lowest layer
Header-only helpers that know nothing of cities, rendering or the game. Everything may include them (`#include "datafs.hpp"`, the folder is on every search path); they include only one another. The namespace is still `geo`, where they came from.

| File | For |
|---|---|
| `datafs.hpp` | reads files from packs, loose folders or the web |
| `json.hpp` | a small JSON value, parser and writer |
| `fast_num.hpp` | a quick exact `strtod` |
| `tune.hpp` | `TUNE`: numbers kept in `runtime/tune/*.conf` |
| `mem_cap.hpp` | what the memory cap asks of everybody |
| `stage_ms.hpp` | where a frame's CPU time goes (`GP_STEPLOG=1`) |
