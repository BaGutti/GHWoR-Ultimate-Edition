// The strumming arm's swing (src/strum_arm.cpp): the elbow turned about the line from the shoulder to the hand. Only
// numbers in and out, so it can be checked without the game.
#pragma once

#include <array>
#include <cmath>

namespace ghwor::strum {

using Vec = std::array<double, 3>;
using Quat = std::array<double, 4>;  // x, y, z, w

inline Quat Conjugate(const Quat& q) { return {-q[0], -q[1], -q[2], q[3]}; }
inline Quat Multiply(const Quat& a, const Quat& b) {
  return {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
          a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
}
inline Vec Rotate(const Quat& q, const Vec& v) {
  const Quat r = Multiply(Multiply(q, {v[0], v[1], v[2], 0.0}), Conjugate(q));
  return {r[0], r[1], r[2]};
}

// An arm's bones as a pose has them, each in its parent's space. The game writes a rotation as the inverse of the usual
// quaternion (its matrices take row vectors), as here.
struct Arm {
  Quat upper, fore, hand;     // the rotations of Bone_Bicep_R, Bone_Forearm_R and Bone_Palm_R
  Vec elbow, wrist;           // the places of the forearm and of the hand in their parents
};

// Swings the elbow `degrees` about the line from the shoulder to the hand, the hand's place and turn kept. Positive is
// forward, out of the guitar's front, for a right arm. False: nothing to turn (the arm has no such line).
inline bool Swing(Arm& arm, double degrees) {
  const Quat upper = Conjugate(arm.upper), fore = Conjugate(arm.fore), hand = Conjugate(arm.hand);
  const Quat to_hand = Multiply(upper, fore);
  const Vec elbow = Rotate(upper, arm.elbow), wrist = Rotate(to_hand, arm.wrist);
  const Vec line = {elbow[0] + wrist[0], elbow[1] + wrist[1], elbow[2] + wrist[2]};
  const double length = std::sqrt(line[0] * line[0] + line[1] * line[1] + line[2] * line[2]);
  if (!(length > 1e-4) || !std::isfinite(length) || !std::isfinite(degrees)) return false;
  const double half = -degrees * 3.14159265358979323846 / 360.0, s = std::sin(half) / length;
  const Quat turn = {line[0] * s, line[1] * s, line[2] * s, std::cos(half)};
  const Quat new_hand = Multiply(Multiply(Conjugate(to_hand), Multiply(Conjugate(turn), to_hand)), hand);
  arm.upper = Conjugate(Multiply(turn, upper));
  arm.hand = Conjugate(new_hand);
  return true;
}

}  // namespace ghwor::strum
