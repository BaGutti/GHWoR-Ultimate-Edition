// The strumming arm of the guitarists and bassists (test options; both 0 = the game's own code).
//
// The game ties the strumming hand to the guitar with two nodes of the animation tree (the script's hero_arm_branch):
//   - "strumhandnode" (type chordhand; sub_82108318) measures the elbow from the guitar's body, a twist and a roll in
//     degrees, and mixes the hand's clips by them. Those clips place BONE_IK_HAND_GUITAR_R, where the hand has to go.
//   - "Ik" (sub_825D5B48; called by the node's sub_825D8200 and by the job sub_825D8680) bends each of its chains so
//     that the last bone reaches its target. A chain has no direction for the elbow: it stays where the clip has it.
// A body with a longer arm or another trunk than the clips' has its elbow further back, and the forearm goes into the
// guitar.
//
// GHWoRStrumElbowHook swings the elbow about the line from the shoulder to the hand, so the hand stays where it is. It
// runs inside sub_825D5B48, after a chain is bent and before the game blends the result with the clip's pose by the
// chain's strength (IK_SetChainStrength). A chain on its way from one target to another swings as much as it is on the
// guitar's: so the swing comes and goes with the hand's own tie. The pose holds each bone in its parent's space, so what
// hangs from the arm (its twist bones, the cloth) follows.
// The tree bends the same arm twice in a frame: a node of this chain alone (id righthandik), and at the end the body's
// (id Ik, script ik_params), which has the other hand and the feet too. Each starts from the elbow the last one left, so
// only the body's swings it: with both, 20 degrees were 40.
// GHWoRStrumTwistHook adds to the twist the first node measures.

#include "settings.h"
#include "strum_arm.h"

#include <rex/logging/log_category.h>
#include <rex/kernel/title_runtime.h>
#include <rex/ppc/context.h>
#include <rex/ppc/hook.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace {

constexpr uint32_t kStrumTarget = 0x93E5ABD5;  // BONE_IK_HAND_GUITAR_R
constexpr uint32_t kHand = 0x78BC41DF;         // Bone_Palm_R
constexpr uint32_t kGuitarBody = 0x3BB7EE74;   // bone_guitar_body
constexpr uint32_t kPlaces = 2176;             // a pose: 136 rotations (x, y, z, w), then 136 places, 16 bytes each

uint8_t* GuestBase() {
  rex::kernel::TitleRuntime* runtime = REX_RUNTIME();
  return runtime ? runtime->GetMembase().GetBase() : nullptr;
}
uint32_t Load32(const uint8_t* p) {
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}
double LoadFloat(const uint8_t* p) {
  const uint32_t u = Load32(p);
  float f;
  std::memcpy(&f, &u, 4);
  return f;
}
void StoreFloat(uint8_t* p, double value) {
  const float f = float(value);
  uint32_t u;
  std::memcpy(&u, &f, 4);
  p[0] = uint8_t(u >> 24);
  p[1] = uint8_t(u >> 16);
  p[2] = uint8_t(u >> 8);
  p[3] = uint8_t(u);
}

// A bone's name: the skeleton's data (.ske) has the bones' count at +6 and the table of their names at +16.
uint32_t BoneName(const uint8_t* base, uint32_t data, uint32_t bone) {
  const uint32_t count = Load32(base + data + 4) & 0xFFFF, names = Load32(base + data + 16);
  return names && bone < count ? Load32(base + names + 4 * bone) : 0;
}

std::atomic<bool> g_elbow_logged{false}, g_twist_logged{false};

}  // namespace

// [[midasm_hook]] 0x825D7BE4 (hooks/strum_arm.toml; sub_825D5B48, a chain bent, not blended yet): r31 = the chain + 28
// (-12, -8, -4 its bones, 0 the target, +4 the new target, +32 how far it is on the new one, 0 to 1), r30 = the pose,
// r29 = the skeleton's data, r1 + 2340 = the node's chains.
void GHWoRStrumElbowHook(PPCRegister& r1, PPCRegister& r29, PPCRegister& r30, PPCRegister& r31) {
  const double most = std::clamp(ghwor::GetSettings().strum_elbow_degrees.Get(), -90.0, 90.0);
  if (most == 0.0) return;
  uint8_t* base = GuestBase();
  if (!base || Load32(base + r1.u32 + 2340) < 2) return;
  const uint8_t* chain = base + r31.u32;
  const uint32_t upper = Load32(chain - 12), fore = Load32(chain - 8), hand = Load32(chain - 4);
  if (BoneName(base, r29.u32, hand) != kHand || upper >= 136 || fore >= 136) return;
  const double moved = std::clamp(LoadFloat(chain + 32), 0.0, 1.0);
  const double tied = (BoneName(base, r29.u32, Load32(chain)) == kStrumTarget ? 1.0 - moved : 0.0) +
                      (BoneName(base, r29.u32, Load32(chain + 4)) == kStrumTarget ? moved : 0.0);
  const double degrees = most * tied;
  if (degrees == 0.0) return;
  uint8_t* pose = base + r30.u32;
  const auto turn = [pose](uint32_t bone) {
    const uint8_t* p = pose + 16 * bone;
    return ghwor::strum::Quat{LoadFloat(p), LoadFloat(p + 4), LoadFloat(p + 8), LoadFloat(p + 12)};
  };
  const auto place = [pose](uint32_t bone) {
    const uint8_t* p = pose + kPlaces + 16 * bone;
    return ghwor::strum::Vec{LoadFloat(p), LoadFloat(p + 4), LoadFloat(p + 8)};
  };
  ghwor::strum::Arm arm{turn(upper), turn(fore), turn(hand), place(fore), place(hand)};
  if (!ghwor::strum::Swing(arm, degrees)) return;
  for (int k = 0; k < 4; ++k) {
    StoreFloat(pose + 16 * upper + 4 * k, arm.upper[k]);
    StoreFloat(pose + 16 * hand + 4 * k, arm.hand[k]);
  }
  if (!g_elbow_logged.exchange(true, std::memory_order_relaxed)) {
    REXLOG_INFO("[strum arm] the strumming elbow is swung {:.1f} degrees", most);
  }
}

// [[midasm_hook]] 0x821085D8 (hooks/strum_arm.toml; sub_82108318, at stfs f0,44(r31)): f0 = the elbow's twist in
// degrees, r31 = the node (+76 the bone it is measured from), r27 = the skeleton. The fretting hand's node, which
// measures from another bone, keeps its own.
void GHWoRStrumTwistHook(PPCRegister& r27, PPCRegister& r31, PPCRegister& f0) {
  const double degrees = std::clamp(ghwor::GetSettings().strum_twist_degrees.Get(), -90.0, 90.0);
  if (degrees == 0.0) return;
  const uint8_t* base = GuestBase();
  if (!base) return;
  const uint32_t holder = Load32(base + r27.u32 + 8), data = holder ? Load32(base + holder + 4) : 0;
  if (!data || BoneName(base, data, Load32(base + r31.u32 + 76)) != kGuitarBody) return;
  f0.f64 = double(float(f0.f64 + degrees));
  if (!g_twist_logged.exchange(true, std::memory_order_relaxed)) {
    REXLOG_INFO("[strum arm] the strumming hand's clips are chosen {:.1f} degrees further", degrees);
  }
}
