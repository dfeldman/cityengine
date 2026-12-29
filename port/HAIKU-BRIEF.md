# Brief for a Haiku landmark-porting agent (the lead fills in ROWS and AGENT)

Port the landmark builders listed under ROWS from TS (src/render/landmarks/**) to the header-only C++17 port in
/Users/dfeldman/cityengine/port, and wire them into the tests and into Godot.

**Hard limits**
- Do not spawn subagents.
- Do not commit. Other sessions share this checkout.
- Do not edit src/, native/, docs/NATIVE.md, port/godot/src/ground_port.h, port/godot/src/ride_port.cpp or
  port/geo/city_data.hpp.
- Keep tool output small: use tail and head.
- You may work for many turns without asking.

**Learn the conventions first**
- Read port/LANDMARKS-PORT.md.
- Read port/LANDMARKS-PLAN.md, especially "Model routing and exit ramp". Follow it.
- Compare one example pair: src/render/landmarks/paris/flamel-house.ts against port/geo/landmarks/paris_flamel_house.hpp.
- See how port/golden/landmarks.ts adds `lm(name, fn, fit)` cases, and how `build()` in port/tests/landmarks_test.cpp
  dispatches them.
- See the dispatch table `table()` in port/godot/src/landmarks_port.cpp. One row there is all Godot needs.
- port/landmarks-status.csv lists, for each builder, the helpers it still lacks. Its columns are key, city, uses, status,
  file, fn, file_lines, missing_helpers.
- The ported shared helpers live in port/geo/landmarks/*.hpp. Reuse them and never re-implement one.

**Translation rules**
- Translate line by line. Keep the TS names.
- Put a `// file.ts:N` tag on every block.
- Use namespace geo, with TS constants as constexpr.
- Put file-local helpers in a `<file>_ts` namespace, so they can't collide with existing geo:: symbols.
- Where the TS uses Math.*, use the V8-faithful helpers: js_trig.hpp, js_tan.hpp, js_atrig.hpp, jsnum.hpp.
- Keep the TS order of operations.
- Never put a `//` comment on a line where code continues after it.
- Never hard-code outputs, and never special-case the test fits.
- Side channels: rotors, grounds, decks, water (MeshBuilder.water, golden `W`) and signs (MeshBuilder.signs, golden `SG`; geo::sign / signPoint / signText in landmarks/signage.hpp) are REAL: port them like the TS, they are compared. Never include signs.hpp or buildings.hpp from a landmark header (it puts geo::Storey/CREAM in every TU); signage.hpp is enough. Affiches are still a documented no-op. Plants are recorded but the golden only compares `PL` for names in PL_PORTED; signs likewise `SG` for names in port/golden/sg-ported.json (add a key there when its builder fills `signs` and passes a golden run with SGALL=1).

**Exit ramp (mandatory)**
- Each builder gets at most 3 compile-and-test cycles after its first complete draft.
- Stop at once on a builder that needs an unported shared helper longer than about 80 lines, or a construct you can't
  translate faithfully.
- For each such builder:
  - append this line to port/landmarks-claims.tsv:
    `<file relative to src/render/landmarks>\tAGENT\t<date>\tescalate\t<one-line reason>`;
  - leave it out of Godot's `table()` and out of the test dispatch;
  - carry on with the others.
- If your context gets large, stop cleanly after the last builder that is fully verified, and report what is left.

**Process (mandatory)**
- Run every build and test in the foreground with a long timeout (600000 ms), one at a time.
- Read each result before the next step.
- Never start background pollers or `until [ -f ... ]` loops.
- Wrap each scons and check.sh run in the shared lock, and always release it:
  `until mkdir /tmp/gp-build.lock 2>/dev/null; do sleep 5; done; <cmd>; rmdir /tmp/gp-build.lock`
- To iterate quickly, regenerate the golden (the command is in the header of port/golden/landmarks.ts), then build and run
  just the landmarks test:
  `cd /Users/dfeldman/cityengine && clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/landmarks_test.cpp -o port/build/landmarks_test && port/build/landmarks_test | tail -5`

**Final verification, in this order**
1. Regenerate the golden.
2. landmarks_test reports 0 failed.
3. `bash port/tools/check.sh` gives 60 lines starting with `ok`, none with FAIL.
4. `cd port/godot && scons -j6 platform=macos target=template_release` succeeds.
5. `~/godot-tools/Godot.app/Contents/MacOS/Godot --headless --path port/godot -- --ride-smoke=40 --city=louvre-mini`
   prints a RIDE-SMOKE line with PASS.

**Only then**
- Set St=V in LANDMARKS-50.md for each finished row.
- Add the finished rows to landmarks-claims.tsv under AGENT.
- Append a short "Ported here" note to LANDMARKS-PORT.md.
- Run `npx vite-node port/tools/lm-status.ts | tail -1`.

**Final report** (under 200 words)
- finished rows;
- escalations, with reasons;
- the landmarks_test count;
- the check.sh ok count;
- the scons result;
- the smoke line.

**Running beside other agents (up to 3 at once, 2026-12-16)**
- Port only the source files assigned to you. Others own the rest.
- Shared files (port/golden/landmarks.ts, port/tests/landmarks_test.cpp, port/godot/src/landmarks_port.cpp,
  landmarks-claims.tsv, LANDMARKS-*.md, SCOPE.md) take only small Edits. Re-read before each one, because another agent
  may have just changed it.
- Put each builder in its own new .hpp. Add its #include, test dispatch line and Godot table row only after
  `clang++ -std=c++17 -fsyntax-only -Iport/base -Iport/geo <your.hpp>` passes. A broken include stops every agent's build.
- Hold the lock /tmp/gp-build.lock for every golden regeneration, landmarks_test build and run, check.sh run and scons
  build. They share outputs: port/golden/out/landmarks.jsonl and port/build/.
- A failure in another agent's builder is not yours to fix. Note it in your report.
- Godot smoke for Paris uses louvre-mini or cite-mini, never full paris-centre (memory).
- Run every command that takes the lock with run_in_background, the mkdir, the work and the rmdir all in that one
  command. A foreground command the harness kills while it holds the lock leaves the lock stale and stops every agent.
- Remove the lock only from inside the same command that created it. Never delete anything under port/build/.
- If the lock looks stale (no build running for 15+ minutes), stop and report it; do not remove it yourself.
