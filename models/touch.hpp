// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A finger on a tone field: where, and what it does there.
#pragma once

namespace grmh
{
// a place on a tone field, in its radius (-1..1): x along the field's long axis, y along its short axis; (0, 0) the
// apex of its dome, the 'D' sweet spot [A15]
struct FieldPoint
{
    double x = 0.0, y = 0.0;

    bool operator==(const FieldPoint& o) const { return x == o.x && y == o.y; }
};

// what a finger does to a field, as the engine plays it: strikes it, lays itself on it (and damps it, until lifted), or
// lifts what lay there
enum class TouchKind
{
    strike,
    rest,
    lift
};
} // namespace grmh
