#pragma once

#include "cascade.hpp"

void cascade_test_macro();
void matchload();
void leave_loader();
// level = which pin in that goal's stack this is (Cascade::ONE for an empty goal)
void prepare_score(Cascade::LiftHeight level);
void score(Cascade::LiftHeight level = Cascade::ONE);
void lower_lift();
void pickup();
void back_intake();
void flip_toggle();