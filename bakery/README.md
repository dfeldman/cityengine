# The bakery: the new bake

Makes the files of a city that the game reads. It works like a CI system, for assets instead of code: steps with declared inputs, run only when something changed, tested before anything uses them, and every result traceable to its sources.

It grows here, on the branch `port-traced`, beside the C++ game, and will replace `tools/bake.ts`, `port/tools/postbake.py` and the scripts round them. **We say "bake", never "build"**: buildings are something else. The whole plan and the reasons: [plans/bake-refactor/PLAN.md](../plans/bake-refactor/PLAN.md).

## Use

    bakery/bake cite-mini                 what is needed, and no more
    bakery/bake plan paris-centre         what would run, and why
    bakery/bake tests cite-mini           what was tested, what was found
    bakery/bake trace cite-mini           steps, versions, settings, input files, all with hashes
    bakery/bake trace cite-mini public/cities/cite-mini/post/surfaces.bin
    bakery/bake help                      the rest
    python3 bakery/tests/test_runner.py   the runner's own tests (seconds)

The game's folders are not touched. `bake lay BAKE FOLDER` puts the files of a bake into a folder you name.

## Where it stands (29 December 2026)

- Done: runner, store, tests as steps, trace, clean. The four steps of the old post-bake (`places`, `profile`, `words`, `surfaces`), which still use its modules in `port/tools/postbake`.
- The tiles still come from the old bake: steps read them as `map:` files. The old bake itself is not in here yet; first its two lines of work must be joined (plan, phase 0).
- The files equal those of `postbake.py`, byte for byte, but for two things: `profile.json` no longer keeps keys of its former self that no source has, and a test area gets its city's lists of holes, decks and tunnels.
- Not yet: pinned sources and made assets, credits, zones, work by square, publishing, `stamp.json` for the game.

## A recipe: `recipes/<map>.json`

```json
{"extends": "standard", "data": "paris-centre",
 "products": {"surfaces": ["+", "one-more-step"]},
 "tests": {"surfaces": ["+", "test-one-more"]},
 "params": {"test-surfaces": {"highest": 600}}}
```

- A **product** is made by a chain of steps: the first makes it, each later one refines it. `"+"` is the chain of the recipe it extends. Readers of a product always get the end of the chain, so a step in the middle needs no other change.
- `game` in `standard.json` says which products go into the game, and where. Every other product is an intermediate and may be deleted.
- A difference between cities is a step or a parameter in a recipe. **No step, and nothing in the runner, may know a city's name**; `tests/test_runner.py` looks for them.

## A step: `steps/<name>/step.json` and its code

| Key | |
|---|---|
| `does` | one sentence |
| `reads` | `{input: from}`. From is `data:...` (files of `port/data`, `{data}` is the city's folder), `map:...` (tiles of the old bake) or `product:<name>`. A `?` at the end, or `{"from": ..., "optional": true}` for a product: it may be absent |
| `writes` | the files it makes, all of them; anything else is an error |
| `params` | `{name: {"type", "default", "does"}}` |
| `run`, `code` | the command; every file of its code: beside `step.json`, `repo:...` or `lib:...` |
| `refines` | it takes what the step before it made, as the input `before` |
| `tests` | it is a test |
| `path` | folders of the checkout for Python's imports |

The program finds `$JOB`, a JSON file with the folders of its inputs, its parameters and the folder to write to. Any language will do; `lib/job.py` reads it for Python.

It runs in a **clean room**: copies of its inputs and code, an empty environment, no network, no view of the checkout or the home folder. So an input that was not declared fails at once. An error stops it; there is no "warn and go on".

## A test

A step with `"tests": true`, named in the recipe under the product it looks at (input `tested`), or under `bake` for the whole. It notes each check with `check(name, ok, found)` and ends with `done()` (`lib/testing.py`); `note()` is for what is worth knowing but stops nothing. Results are stored and stand in the bake's record.

If one fails, nothing that needs the product is made, the bake gets no ID, and the current bake stays. Products that do not depend on it are still made and tested, so one run shows all faults. A test reads a format on its own account; sharing the writer's code finds nothing.

## The store: `~/city-store` (or `CITY_STORE`)

Every content under its own hash, outside the checkout. A step's key is the hash of its code, the program's version, its parameters and the content of its inputs; a result is only ever found by that key. Contents are checked when they are read. `--fresh` makes everything again and fails if a step gives other files than before.

`bake clean` says what it would delete, `--yes` does it: results that no current bake uses, and files of older bakes. It keeps the current bake of each map, **the record of every bake** with the exact code and data it was made from, and whatever it does not know.
