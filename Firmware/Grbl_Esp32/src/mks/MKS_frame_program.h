#pragma once

// Builds the G-code for one frame outline. Hardware independent so it can be tested on a host.

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

struct FrameProgram {
    float x_min;
    float y_min;
    float x_max;
    float y_max;
    int   feed_rate;
    int   coord_select;           // 0..5 for G54..G59
    int   previous_coord_select;  // restored after the outline
    float previous_feed_rate;     // restored if greater than 0
    bool  restore_inches;
    bool  restore_incremental;
    bool  restore_inverse_time;
};

inline bool frame_program_append(char* out, size_t size, size_t& used, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int length = vsnprintf(out + used, size - used, format, args);
    va_end(args);
    if (length < 0 || static_cast<size_t>(length) >= size - used) {
        return false;
    }
    used += length;
    return true;
}

inline bool frame_program_restore(char* out, size_t size, size_t& used, const FrameProgram& frame) {
    bool ok = true;
    if (frame.previous_feed_rate > 0) {
        ok = ok && frame_program_append(out, size, used, "F%.3f\n", frame.previous_feed_rate);
    }
    if (frame.coord_select != frame.previous_coord_select) {
        ok = ok && frame_program_append(out, size, used, "G%d\n", 54 + frame.previous_coord_select);
    }
    if (frame.restore_inches) {
        ok = ok && frame_program_append(out, size, used, "G20\n");
    }
    if (frame.restore_incremental) {
        ok = ok && frame_program_append(out, size, used, "G91\n");
    }
    if (frame.restore_inverse_time) {
        ok = ok && frame_program_append(out, size, used, "G93\n");
    }
    return ok;
}

// Laser off and absolute millimeters in the coordinate system of the frame.
inline bool frame_program_begin(char* out, size_t size, size_t& used, const FrameProgram& frame) {
    bool ok = frame_program_append(out, size, used, "M5\nG21 G90 G94\n");
    if (frame.coord_select != frame.previous_coord_select) {
        ok = ok && frame_program_append(out, size, used, "G%d\n", 54 + frame.coord_select);
    }
    return ok;
}

// One outline, ending at its start point so that it can be repeated without travelling.
// The whole outline is one block, so the laser-on command is never queued without laser-off.
// Returns false and an empty string if it does not fit.
inline bool build_frame_program(char* out, size_t size, const FrameProgram& frame) {
    if (size == 0) {
        return false;
    }
    size_t used = 0;
    bool   ok   = frame_program_begin(out, size, used, frame);
    ok = ok && frame_program_append(out, size, used, "G0 X%.3f Y%.3f\n", frame.x_min, frame.y_min);
    ok = ok && frame_program_append(out, size, used, "M3 S5\n");
    ok = ok && frame_program_append(out, size, used, "G1 Y%.3f F%d\n", frame.y_max, frame.feed_rate);
    ok = ok && frame_program_append(out, size, used, "G1 X%.3f\n", frame.x_max);
    ok = ok && frame_program_append(out, size, used, "G1 Y%.3f\n", frame.y_min);
    ok = ok && frame_program_append(out, size, used, "G1 X%.3f\n", frame.x_min);
    ok = ok && frame_program_append(out, size, used, "M5\n");
    ok = ok && frame_program_restore(out, size, used, frame);
    if (!ok) {
        out[0] = '\0';
    }
    return ok;
}

// Moves back to the work origin after framing has been confirmed or cancelled.
inline bool build_frame_return(char* out, size_t size, const FrameProgram& frame) {
    if (size == 0) {
        return false;
    }
    size_t used = 0;
    bool   ok   = frame_program_begin(out, size, used, frame);
    ok = ok && frame_program_append(out, size, used, "G0 X0 Y0\n");
    ok = ok && frame_program_restore(out, size, used, frame);
    if (!ok) {
        out[0] = '\0';
    }
    return ok;
}
