// Off-robot checks of the distance-reset geometry (include/wall_reset_math.hpp).
//
//   g++ -std=c++17 -O2 -Iinclude tools/distance_reset_test.cpp -o distance_reset_test && ./distance_reset_test
#include <cstdio>
#include <cstdlib>
#include "wall_reset_math.hpp"
using namespace wallreset;

const double SIZE = 140.41;
int fails = 0;
void near(const char* what, double got, double want, double tol = 1e-6) {
  if (!(std::fabs(got - want) <= tol)) {
    printf("FAIL %s: got %.6f, want %.6f\n", what, got, want);
    fails++;
  }
}

int main() {
  // A front sensor 5 in ahead of center, facing the far wall from (30, 100): the face is at y = 105, the wall 35.41 away
  {
    Mount m{0, 5, 0};
    Hit h = cast({30, 100, 0}, m, SIZE);
    if (h.wall != Wall::NORTH) printf("FAIL front wall %s\n", wall_name(h.wall)), fails++;
    near("front expected", h.expected, SIZE - 105);
    near("front incidence", h.incidence, 0);
    near("front solve", solve({0, 0, 0}, m, Wall::NORTH, 35.41, SIZE), 100, 1e-9);
  }
  // Same sensor, robot facing east (90): beam hits the east wall, sensor face at x = 35
  {
    Mount m{0, 5, 0};
    Hit h = cast({30, 100, 90}, m, SIZE);
    if (h.wall != Wall::EAST) printf("FAIL east wall %s\n", wall_name(h.wall)), fails++;
    near("east expected", h.expected, SIZE - 35);
  }
  // A left sensor 6 in left and 2 in behind center, robot facing south (180): beam points east
  {
    Mount m{-6, -2, -90};
    Pose p{50, 40, 180};
    Hit h = cast(p, m, SIZE);
    if (h.wall != Wall::EAST) printf("FAIL left wall %s\n", wall_name(h.wall)), fails++;
    // Facing south, the robot's left is east: the sensor is 6 in east of center, at x = 56
    near("left expected", h.expected, SIZE - 56);
  }
  // Round trip at random poses and mounts: the reading cast() predicts solves back to the pose's own coordinate
  srand(1);
  auto rnd = [](double lo, double hi) { return lo + (hi - lo) * rand() / RAND_MAX; };
  int checked = 0;
  for (int k = 0; k < 20000; k++) {
    Pose p{rnd(15, SIZE - 15), rnd(15, SIZE - 15), rnd(-360, 360)};
    Mount m{rnd(-7, 7), rnd(-7, 7), (double)(90 * (rand() % 4)) + rnd(-5, 5)};
    Hit h = cast(p, m, SIZE);
    if (h.wall == Wall::NONE) continue;
    double got = solve(p, m, h.wall, h.expected, SIZE);
    near("round trip", got, corrects_x(h.wall) ? p.x : p.y, 1e-6);
    // and a reading 1 in long puts the robot 1 in * cos(incidence) further from that wall
    double moved = solve(p, m, h.wall, h.expected + 1, SIZE) - got;
    near("1 in long", std::fabs(moved), std::cos(to_rad(h.incidence)), 1e-6);
    checked++;
  }
  // Naming the wall: agrees with cast() on the wall it picks, reads past 90 deg for a wall behind the beam, and with
  // four sensors at right angles exactly one faces any wall at any heading (never more than 45 deg off)
  for (int k = 0; k < 20000; k++) {
    Pose p{rnd(15, SIZE - 15), rnd(15, SIZE - 15), rnd(-360, 360)};
    Mount m{rnd(-7, 7), rnd(-7, 7), (double)(90 * (rand() % 4)) + rnd(-5, 5)};
    Hit h = cast(p, m, SIZE), n = cast_at(p, m, h.wall, SIZE);
    near("named expected", n.expected, h.expected, 1e-6);
    near("named incidence", n.incidence, h.incidence, 1e-6);
    Wall opposite = h.wall == Wall::WEST ? Wall::EAST : h.wall == Wall::EAST ? Wall::WEST : h.wall == Wall::SOUTH ? Wall::NORTH : Wall::SOUTH;
    near("opposite wall", cast_at(p, m, opposite, SIZE).incidence, 180 - h.incidence, 1e-6);
    // Only the heading picks the sensor: a position that's way off doesn't change it
    near("position doesn't matter", cast_at({p.x + 60, p.y - 60, p.theta}, m, h.wall, SIZE).incidence, h.incidence, 1e-6);
    // cast_facing: the squarest wall, whatever the position
    Hit facing = cast_facing({p.x + 60, p.y - 60, p.theta}, m, SIZE);
    for (Wall w : {Wall::WEST, Wall::EAST, Wall::SOUTH, Wall::NORTH})
      if (cast_at(p, m, w, SIZE).incidence < facing.incidence - 1e-6) printf("FAIL %s is squarer than %s\n", wall_name(w), wall_name(facing.wall)), fails++;
    double best = 999;
    for (double f : {0.0, 180.0, -90.0, 90.0}) best = std::min(best, cast_at(p, {0, 0, f}, h.wall, SIZE).incidence);
    if (best > 45 + 1e-6) printf("FAIL nothing faces the %s wall at %.1f\n", wall_name(h.wall), p.theta), fails++;
  }
  // After a loop score in skills(): facing east, the right sensor has the south wall and the back one the west wall
  near("right on south", cast_at({44, 25, 90}, {6, 0, 90}, Wall::SOUTH, SIZE).expected, 19);
  near("back on west", cast_at({44, 25, 90}, {0, -6, 180}, Wall::WEST, SIZE).expected, 38);

  // What the right and back sensors face at each square heading, in north, east, south, west order
  const Wall right_sees[] = {Wall::EAST, Wall::SOUTH, Wall::WEST, Wall::NORTH}, back_sees[] = {Wall::SOUTH, Wall::WEST, Wall::NORTH, Wall::EAST};
  for (int k = 0; k < 4; k++)
    for (double off : {-15.0, 0.0, 15.0}) {
      Pose p{44, 25, 90.0 * k + off};
      Wall r = cast_facing(p, {6, 0, 90}, SIZE).wall, b = cast_facing(p, {0, -6, 180}, SIZE).wall;
      if (r != right_sees[k] || b != back_sees[k]) printf("FAIL at %.0f right faces %s, back faces %s\n", p.theta, wall_name(r), wall_name(b)), fails++;
    }

  // Frames: skills-style start, odom (0, 0, 0) is (9, 70.2) facing east
  {
    Pose origin{9, 70.2, 90};
    Pose f = to_field(origin, {0, 10, 0});  // 10 in forward
    near("fwd x", f.x, 19); near("fwd y", f.y, 70.2); near("fwd t", f.theta, 90);
    f = to_field(origin, {10, 0, 0});  // 10 in right of start, which is south
    near("right x", f.x, 9); near("right y", f.y, 60.2);
    for (int k = 0; k < 1000; k++) {
      Pose o{rnd(-50, 50), rnd(-50, 50), rnd(-180, 180)}, org{rnd(0, SIZE), rnd(0, SIZE), rnd(-180, 180)};
      Pose back = to_odom(org, to_field(org, o));
      near("frame x", back.x, o.x, 1e-9); near("frame y", back.y, o.y, 1e-9); near("frame t", back.theta, o.theta, 1e-9);
    }
  }
  near("median odd", median({3, 1, 2}), 2);
  near("median even", median({4, 1, 3, 2}), 2.5);

  printf("%s (%d random round trips)\n", fails ? "FAILED" : "all passed", checked);
  return fails ? 1 : 0;
}
