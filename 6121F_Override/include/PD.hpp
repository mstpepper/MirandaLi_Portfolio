#pragma once

class PD {
    public:
      float kP;
      float kD;
      float prevPosition;

      PD(float kP, float kD) : kP(kP), kD(kD), prevPosition(0) {}

      // Derivative is taken on the measured position, not the error, so changing the
      // target (even every loop, like in opcontrol) never spikes or cancels the D term.
      float update(const float error, const float position) {
        float derivative = -(position - prevPosition);
        prevPosition = position;

        return error * kP + derivative * kD;
      }

      // Seed prevPosition so the next update doesn't produce a derivative spike
      // (call after the encoders are tared)
      void reset(const float position = 0) { prevPosition = position; }
};
