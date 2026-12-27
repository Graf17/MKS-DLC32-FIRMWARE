// Run from the repository root:
//   g++ -std=c++11 -Wall -o /tmp/test_frame_program Firmware/embedded/tests/test_frame_program.cpp && /tmp/test_frame_program
#include <assert.h>
#include <string.h>

#include <string>

#include "../../Grbl_Esp32/src/mks/MKS_frame_program.h"

int main() {
    FrameProgram frame = {};
    frame.x_min        = 10;
    frame.y_min        = 20;
    frame.x_max        = 110;
    frame.y_max        = 220;
    frame.feed_rate    = 3000;

    char program[384];

    // Laser off while travelling to the start point; the outline ends there, without going home.
    assert(build_frame_program(program, sizeof(program), frame));
    assert(std::string(program) ==
           "M5\nG21 G90 G94\n"
           "G0 X10.000 Y20.000\n"
           "M3 S5\n"
           "G1 Y220.000 F3000\nG1 X110.000\nG1 Y20.000\nG1 X10.000\n"
           "M5\n");
    assert(build_frame_return(program, sizeof(program), frame));
    assert(std::string(program) == "M5\nG21 G90 G94\nG0 X0 Y0\n");

    // The caller's modal state is restored after the outline and after returning.
    frame.coord_select         = 1;
    frame.previous_feed_rate   = 600;
    frame.restore_inches       = true;
    frame.restore_incremental  = true;
    assert(build_frame_return(program, sizeof(program), frame));
    assert(strstr(program, "G94\nG55\nG0 X0 Y0\nF600.000\nG54\nG20\nG91\n"));
    assert(build_frame_program(program, sizeof(program), frame));
    assert(strstr(program, "G94\nG55\nG0 X10.000"));
    assert(strstr(program, "M5\nF600.000\nG54\nG20\nG91\n"));

    // Truncation must never leave a partial program that could switch the laser on.
    size_t complete = strlen(program);
    for (size_t size = 1; size <= complete; size++) {
        assert(!build_frame_program(program, size, frame));
        assert(program[0] == '\0');
    }
    return 0;
}
