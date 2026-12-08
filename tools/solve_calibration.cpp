// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Run by the build: solves the calibrations (core/calibration_solver.hpp) and writes them as a header, every double
// exact (hexadecimal), for core/instrument.hpp. The build runs it again whenever it is rebuilt, that is whenever a
// header it includes (data or networks) changes. Usage: solve_calibration <header to write>
#include <cstdio>
#include <exception>

#include "../core/calibration_solver.hpp"

namespace
{
void write_measured(std::FILE* out, const char* name, const grmh::Measured& m)
{
    std::fprintf(out, "inline constexpr double %s[2] = {%a, %a}; // value, spread\n", name, m.value, m.spread);
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::fprintf(stderr, "usage: solve_calibration <header to write>\n");
        return 2;
    }
    try
    {
        const grmh::Calibration c = grmh::solve_calibration();
        std::FILE* out = std::fopen(argv[1], "w");
        if (out == nullptr)
        {
            std::fprintf(stderr, "solve_calibration: cannot write %s\n", argv[1]);
            return 1;
        }
        std::fprintf(out, "// Written by tools/solve_calibration when the plugin is built: the calibrations of\n"
                          "// core/calibration_solver.hpp, every double exact. Do not edit.\n"
                          "#pragma once\n\nnamespace grmh::solved\n{\n");
        write_measured(out, "OCTAVE", c.participation.octave);
        write_measured(out, "FIFTH", c.participation.fifth);
        write_measured(out, "UNTUNED", c.participation.untuned);
        write_measured(out, "CLICK", c.participation.click);
        std::fprintf(out, "inline constexpr double COUPLING_RATE = %a; // g, 1/s\n", c.coupling_rate);
        std::fprintf(out, "inline constexpr double MISTUNING_SPREAD = %a; // relative, rms\n", c.mistuning_spread);
        std::fprintf(out, "} // namespace grmh::solved\n");
        return std::fclose(out) == 0 ? 0 : 1;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "solve_calibration: %s\n", e.what());
        return 1;
    }
}
