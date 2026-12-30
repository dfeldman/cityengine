// dogs_spec.hpp — assetkit/dogkit/src/spec.ts's DogSpec. The numeric fields are the PARAMS table's keys, in its order; the table itself (ranges, defaults) and the breeds are GENERATED
// (dog_presets.hpp, runtime/tools/gen-dog-presets.ts), so none of the data is hand-typed.
#pragma once
#include <string>
namespace geo {
namespace dogs {
struct DogSpec {
  double seed = 1;
  double height = 0, length = 0, legLength = 0, mass = 0, chestWidth = 0, tuck = 0, backSlope = 0, bone = 0, pawSize = 0, angulation = 0, neckLength = 0, neckThickness = 0, neckAngle = 0, headSize = 0,
         skullWidth = 0, snoutLength = 0, snoutWidth = 0, stop = 0, jowls = 0, earLength = 0, earWidth = 0, earLift = 0, earFold = 0, earBack = 0, earRound = 0, tailLength = 0, tailThickness = 0,
         tailCarriage = 0, tailCurl = 0, furLength = 0, furShag = 0, feathering = 0, ruff = 0, whiteAmount = 0, mask = 0, patternScale = 0;
  std::string coatPattern, baseColor, markColor, whiteColor, noseColor, eyeColor;
};
struct ParamInfo { const char* key; double DogSpec::*m; double min, max, step, def; };
}  // namespace dogs
}  // namespace geo
