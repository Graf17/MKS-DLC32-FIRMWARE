#pragma once

#include "i2s_out_xyz_mks_dlc32.h"

#define FALCON1_XY_PROFILE

#undef N_AXIS
#define N_AXIS 2

#undef USR_Z_MOTOR
#undef Z_DISABLE_PIN
#undef Z_DIRECTION_PIN
#undef Z_STEP_PIN
#undef Z_LIMIT_PIN

// Report 0/0 after homing: the carriage rests one pull-off (1 mm) away from the switches,
// so that moving to X0 Y0 does not trigger them.
#define DEFAULT_X_HOMING_MPOS       (-DEFAULT_HOMING_PULLOFF)
#define DEFAULT_Y_HOMING_MPOS       (-DEFAULT_HOMING_PULLOFF)

// Shown on the touchscreen "Tool" page.
#undef FW_NAME
#define FW_NAME                     "Firmware: V2.31-Falcon1 (2026-12-27)"

// Laser mode: no output on G0 travel moves, M4 supported.
#undef SPINDLE_TYPE
#define SPINDLE_TYPE                SpindleType::LASER
#define LASER_OUTPUT_PIN            SPINDLE_OUTPUT_PIN
