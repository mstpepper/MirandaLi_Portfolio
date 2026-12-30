#include "main.h"
#include "distance_reset.hpp"

#include <vector>

using namespace wallreset;

namespace {
const char* SIDE_NAMES[DistanceReset::SENSORS] = {"front", "back", "left", "right"};
}

DistanceReset::DistanceReset(const std::array<SensorConfig, SENSORS>& c, double field_size)
    : sensors{pros::Distance(c[0].port), pros::Distance(c[1].port), pros::Distance(c[2].port), pros::Distance(c[3].port)},
      config(c),
      size(field_size) {}

void DistanceReset::start_set(Pose field_pose) {
  origin = field_pose;
  x_anchored = y_anchored = true;
}

void DistanceReset::odom_xy_zero() {
  // A held odom move would chase its old target once the coordinates change, so stop holding first
  ez::e_mode mode = chassis.drive_mode_get();
  if (mode == ez::POINT_TO_POINT || mode == ez::PURE_PURSUIT) chassis.drive_mode_set(ez::DISABLE);

  Pose f = field_pose();
  origin.x = f.x;
  origin.y = f.y;
  chassis.odom_xy_set(0, 0);
}

Pose DistanceReset::field_pose() const {
  return to_field(origin, {chassis.odom_x_get(), chassis.odom_y_get(), chassis.odom_theta_get()});
}

DistanceReset::Report DistanceReset::reset(Side side, Options o) { return reset({side}, o); }

DistanceReset::Report DistanceReset::reset(std::initializer_list<Side> sides, Options o) {
  Use use{};
  for (Side s : sides) use[s] = true;
  return run(use, WallBy::HEADING, {}, o);
}

DistanceReset::Report DistanceReset::reset(Wall wall, Options o) { return run({}, WallBy::HEADING, {wall}, o); }

DistanceReset::Report DistanceReset::reset(std::initializer_list<Wall> walls, Options o) { return run({}, WallBy::HEADING, walls, o); }

DistanceReset::Report DistanceReset::run(Use use, WallBy by, std::initializer_list<Wall> walls, Options o) {
  if (dry_run) o.apply = false;
  Report r = measure(use, by, walls, o);
  if (!r.any()) return r;

  // An axis whose start is still a guess: this reading fixes the start, not odom (a pure shift, odom doesn't move)
  double odom_dx = r.dx, odom_dy = r.dy;
  if (r.x_fixed && !x_anchored) {
    origin.x += r.dx;
    odom_dx = 0;
    x_anchored = true;
    if (o.print) printf("[dist] x anchored: the start is at x %.2f on the field (moved %+.2f)\n", origin.x, r.dx);
  }
  if (r.y_fixed && !y_anchored) {
    origin.y += r.dy;
    odom_dy = 0;
    y_anchored = true;
    if (o.print) printf("[dist] y anchored: the start is at y %.2f on the field (moved %+.2f)\n", origin.y, r.dy);
  }
  if (o.apply && (odom_dx != 0 || odom_dy != 0)) apply_correction(odom_dx, odom_dy);
  return r;
}

DistanceReset::Report DistanceReset::reset_all(Options o) {
  Use use{};
  for (int i = 0; i < SENSORS; i++) use[i] = installed(i);
  return run(use, WallBy::ODOM, {}, o);
}

DistanceReset::Report DistanceReset::check(Options o) {
  o.apply = false;
  o.print = true;
  return reset_all(o);
}

DistanceReset::Report DistanceReset::start_calibrate(Pose guess, std::initializer_list<Side> sides, Options o) {
  // Both axes start as guesses, so whatever the sensors see now anchors the start rather than moving odom
  origin = guess;
  x_anchored = y_anchored = false;
  Use use{};
  for (Side s : sides) use[s] = installed(s);
  Report r = run(use, WallBy::ODOM, {}, o);
  if (o.print)
    printf("[dist] start is (%.2f, %.2f, %.1f) on the field%s%s\n", origin.x, origin.y, origin.theta,
           x_anchored ? "" : ", x still a guess", y_anchored ? "" : ", y still a guess");
  return r;
}

// Waits until odom has the robot (nearly) still: a reading taken while it rolls lands somewhere else than where
// odom is when the reset is applied.  Speeds are measured over 50 ms, so this costs at least that.
bool DistanceReset::wait_until_stopped(const Options& o, double& speed, double& turn_rate) {
  const int window_ms = 50;
  std::uint32_t start = pros::millis();
  Pose prev = field_pose();
  while (true) {
    pros::delay(window_ms);
    Pose now = field_pose();
    speed = std::hypot(now.x - prev.x, now.y - prev.y) * 1000.0 / window_ms;
    turn_rate = std::fabs(std::remainder(now.theta - prev.theta, 360.0)) * 1000.0 / window_ms;
    if (speed <= o.max_speed && turn_rate <= o.max_turn_rate) return true;
    if (pros::millis() - start >= (std::uint32_t)o.settle_timeout_ms) return false;
    prev = now;
  }
}

DistanceReset::Report DistanceReset::measure(Use use, WallBy by, std::initializer_list<Wall> walls, const Options& o) {
  Report report;
  int samples = std::max(1, o.samples);

  // Asked for by name, but not on the robot
  for (int i = 0; i < SENSORS; i++) {
    if (!use[i] || installed(i)) continue;
    use[i] = false;
    report.sensors[i].why = "not on the robot (port 0 in subsystems.hpp)";
    if (o.print) printf("[dist] %-5s: %s\n", SIDE_NAMES[i], report.sensors[i].why.c_str());
  }
  if (walls.size() == 0 && std::none_of(use.begin(), use.end(), [](bool u) { return u; })) return report;

  double speed = 0, turn_rate = 0;
  if (!wait_until_stopped(o, speed, turn_rate)) {
    char why[128];
    snprintf(why, sizeof why, "robot still moving after %d ms (%.1f in/s, %.0f deg/s; max_speed %.1f, max_turn_rate %.0f)",
             o.settle_timeout_ms, speed, turn_rate, o.max_speed, o.max_turn_rate);
    for (int i = 0; i < SENSORS; i++)
      if (use[i]) report.sensors[i].why = why;
    if (o.print) printf("[dist] skipped: %s\n", why);
    return report;
  }

  // Sensors or walls asked for by name: match them up by the heading alone, so it can't pick the wrong wall because
  // odom's position is off.  named[i] is the wall sensor i was matched to
  std::array<Wall, SENSORS> named;
  named.fill(Wall::NONE);
  for (int i = 0; i < SENSORS && by == WallBy::HEADING; i++) {
    if (!use[i]) continue;
    Hit h = cast_facing(field_pose(), config[i].mount, size);
    if (h.incidence <= o.max_incidence) {
      named[i] = h.wall;
      continue;
    }
    char why[128];
    snprintf(why, sizeof why, "not facing a wall: the closest is %s, %.0f deg off square (max_incidence %.0f)",
             wall_name(h.wall), h.incidence, o.max_incidence);
    use[i] = false;
    report.sensors[i].why = why;
    if (o.print) printf("[dist] %-5s: %s\n", SIDE_NAMES[i], why);
  }
  for (Wall w : walls) {
    int best = 0;
    double off = INFINITY;
    for (int i = 0; i < SENSORS; i++) {
      if (!installed(i)) continue;
      double a = cast_at(field_pose(), config[i].mount, w, size).incidence;
      if (a < off) off = a, best = i;
    }
    if (off > o.max_incidence) {
      if (o.print)
        printf("[dist] no sensor faces the %s wall: the closest is %s, %.0f deg off square (max_incidence %.0f)\n",
               wall_name(w), SIDE_NAMES[best], off, o.max_incidence);
      continue;
    }
    use[best] = true;
    named[best] = w;
  }
  if (std::none_of(use.begin(), use.end(), [](bool u) { return u; })) return report;  // nothing left to measure with

  struct Log {
    std::vector<double> readings, deltas;
    std::vector<double> confidences;
    Hit hit;  // from the first good reading: decides the wall for the rest
    int unplugged = 0, nothing = 0, no_wall = 0;
  };
  std::array<Log, SENSORS> logs;

  for (int k = 0; k < samples; k++) {
    if (k > 0) pros::delay(o.sample_ms);
    Pose p = field_pose();
    for (int i = 0; i < SENSORS; i++) {
      if (!use[i]) continue;
      Log& log = logs[i];
      std::int32_t mm = sensors[i].get_distance();
      if (mm == PROS_ERR || mm < 0) {  // nothing on the port, or not a distance sensor
        log.unplugged++;
        continue;
      }
      if (mm == 0 || mm >= 9999) {  // 9999: nothing in range
        log.nothing++;
        continue;
      }
      if (log.readings.empty())
        log.hit = named[i] == Wall::NONE ? cast(p, config[i].mount, size) : cast_at(p, config[i].mount, named[i], size);
      if (log.hit.wall == Wall::NONE) {  // only if odom has the robot off the field
        log.no_wall++;
        continue;
      }
      int conf = mm > 200 ? sensors[i].get_confidence() : 63;  // no confidence under 200 mm; the reading is good there
      double in = mm / 25.4;
      double now = corrects_x(log.hit.wall) ? p.x : p.y;
      log.readings.push_back(in);
      log.confidences.push_back(conf);
      log.deltas.push_back(solve(p, config[i].mount, log.hit.wall, in, size) - now);
    }
  }

  // Judge each sensor on its own
  for (int i = 0; i < SENSORS; i++) {
    if (!use[i]) continue;
    Log& log = logs[i];
    Reading& r = report.sensors[i];
    char why[128] = "";

    if ((int)log.readings.size() < (samples + 1) / 2) {
      if (log.unplugged >= log.nothing && log.unplugged >= log.no_wall)
        snprintf(why, sizeof why, "no distance sensor answering on port %d", config[i].port);
      else if (log.nothing >= log.no_wall)
        snprintf(why, sizeof why, "sees nothing in range (%d of %d readings)", log.nothing, samples);
      else
        snprintf(why, sizeof why, "odom has the robot off the field, is the start pose right?");
    } else {
      r.wall = log.hit.wall;
      r.reading = median(log.readings);
      r.expected = log.hit.expected;
      r.incidence = log.hit.incidence;
      r.confidence = (int)median(log.confidences);
      r.correction = median(log.deltas);
      double spread = *std::max_element(log.deltas.begin(), log.deltas.end()) - *std::min_element(log.deltas.begin(), log.deltas.end());

      // How far along the wall the beam lands from the nearest corner
      Ray ray = sensor_ray(field_pose(), config[i].mount);
      double along = corrects_x(r.wall) ? ray.y + r.expected * ray.dy : ray.x + r.expected * ray.dx;
      double edge = std::min(along, size - along);

      // A reading on an axis whose start is still a guess sets the start (see reset()), so it gets the looser limit
      bool setting_start = !(corrects_x(r.wall) ? x_anchored : y_anchored);
      double limit = setting_start ? o.start_max_correction : o.max_correction;

      // With the wall known from the heading, nothing here has to lean on a start that's only a guess: the first reading sets the start
      // however far off it was, and the corner check waits until the position along the wall has been measured
      bool check_edge = true;
      if (named[i] != Wall::NONE) {
        if (setting_start) limit = INFINITY;
        check_edge = corrects_x(r.wall) ? y_anchored : x_anchored;
      }

      if (r.incidence > o.max_incidence)
        snprintf(why, sizeof why, "the beam is %.0f deg off square with the wall (max_incidence %.0f)", r.incidence, o.max_incidence);
      else if (check_edge && edge < o.min_edge)
        snprintf(why, sizeof why, "the beam lands %.1f in from a corner (min_edge %.1f)", edge, o.min_edge);
      else if (r.reading > o.max_range)
        snprintf(why, sizeof why, "%.1f in is too far to trust (max_range %.0f)", r.reading, o.max_range);
      else if (r.confidence < o.min_confidence)
        snprintf(why, sizeof why, "confidence %d is too low (min_confidence %d)", r.confidence, o.min_confidence);
      else if (spread > o.max_spread)
        snprintf(why, sizeof why, "readings moved %.2f in, is the robot stopped? (max_spread %.2f)", spread, o.max_spread);
      else if (std::fabs(r.correction) > limit)
        snprintf(why, sizeof why, "%+.1f in from odom, something in front of the wall? (%s %.1f)", r.correction,
                 setting_start ? "start_max_correction" : "max_correction", limit);
      else
        r.used = true;
    }
    r.why = why;
  }

  // Combine sensors that fix the same axis
  for (int axis = 0; axis < 2; axis++) {
    bool x = axis == 0;
    std::vector<int> on;
    for (int i = 0; i < SENSORS; i++)
      if (report.sensors[i].used && corrects_x(report.sensors[i].wall) == x) on.push_back(i);
    if (on.empty()) continue;

    // If they disagree by more than their spread allows, trust the one closest to odom: something in front of
    // a wall makes a sensor read short, and that shows up as a bigger correction
    double lo = INFINITY, hi = -INFINITY;
    for (int i : on) lo = std::min(lo, report.sensors[i].correction), hi = std::max(hi, report.sensors[i].correction);
    if (hi - lo > 2 * o.max_spread) {
      int keep = on[0];
      for (int i : on)
        if (std::fabs(report.sensors[i].correction) < std::fabs(report.sensors[keep].correction)) keep = i;
      for (int i : on) {
        if (i == keep) continue;
        report.sensors[i].used = false;
        report.sensors[i].why = std::string("disagrees with ") + SIDE_NAMES[keep];
      }
      on = {keep};
    }

    double sum = 0, weights = 0;
    for (int i : on) {
      double w = 1.0 / std::pow(sigma(report.sensors[i].reading), 2);
      sum += w * report.sensors[i].correction;
      weights += w;
    }
    (x ? report.dx : report.dy) = sum / weights;
    (x ? report.x_fixed : report.y_fixed) = true;
  }

  if (o.print) {
    for (int i = 0; i < SENSORS; i++) {
      if (!use[i]) continue;
      const Reading& r = report.sensors[i];
      if (std::isnan(r.reading))
        printf("[dist] %-5s: %s\n", SIDE_NAMES[i], r.why.c_str());
      else
        printf("[dist] %-5s: %s wall, read %.2f in, odom expects %.2f, %.0f deg off square, conf %d, %c %+.2f%s%s\n",
               SIDE_NAMES[i], wall_name(r.wall), r.reading, r.expected, r.incidence, r.confidence,
               corrects_x(r.wall) ? 'x' : 'y', r.correction, r.used ? "" : ", not used: ", r.why.c_str());
    }
    Pose p = field_pose();
    printf("[dist] %s x %.2f%s, y %.2f%s (field)\n", o.apply ? "reset" : "measured",
           p.x + report.dx, report.x_fixed ? "" : " (unchanged)", p.y + report.dy, report.y_fixed ? "" : " (unchanged)");
  }
  return report;
}

void DistanceReset::apply_correction(double dx, double dy) {
  // A finished odom move keeps steering toward its target while it holds.  Moving odom under it would make it
  // drive the correction out, so stop holding first.  The next motion picks its own mode.
  ez::e_mode mode = chassis.drive_mode_get();
  if (mode == ez::POINT_TO_POINT || mode == ez::PURE_PURSUIT) chassis.drive_mode_set(ez::DISABLE);

  Pose f = field_pose();
  f.x += dx;
  f.y += dy;
  Pose o = to_odom(origin, f);
  chassis.odom_xy_set(o.x, o.y);
}
