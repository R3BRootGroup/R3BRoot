/******************************************************************************
 *   Copyright (C) 2026 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2026 Members of R3B Collaboration                          *
 *                                                                            *
 *             This software is distributed under the terms of the            *
 *                 GNU General Public Licence (GPL) version 3,                *
 *                    copied verbatim in the file "LICENSE".                  *
 *                                                                            *
 * In applying this license GSI does not waive the privileges and immunities  *
 * granted to it by virtue of its status as an Intergovernmental Organization *
 * or submit itself to any jurisdiction.                                      *
 ******************************************************************************/

// ----------------------------------------------------------------------
// Layout of the MUSLI signals, shared by the calibration and online tasks
//
//   signal  1..8  : groups of  2 anodes (type 1, width  50 mm)
//   signal  9..12 : groups of  4 anodes (type 2, width 100 mm)
//   signal 13..14 : groups of  8 anodes (type 3, width 200 mm)
//   signal 15     : group  of 16 anodes (type 4, width 400 mm = active volume)
//   signal 17     : Tref
//   signal 18     : Ttrig
//
// The signals are 1-based in the data classes and 0-based here.
// ----------------------------------------------------------------------

#pragma once

#include <array>

namespace R3B::Musli
{
    struct AnodeType
    {
        int first;    // index of its first group (0-based)
        int nbGroups; // number of groups
        int nbAnodes; // number of anodes in each group
    };

    inline constexpr std::array<AnodeType, 4> AnodeTypes{ { { 0, 8, 2 }, { 8, 4, 4 }, { 12, 2, 8 }, { 14, 1, 16 } } };

    inline constexpr int NbTypes = AnodeTypes.size();
    inline constexpr int NbGroups = 15;
    inline constexpr int NbSignals = 18;

    inline constexpr int GroupOf16 = 14; // index of the group with the 16 anodes
    inline constexpr int Tref = 16;      // index of the reference time
    inline constexpr int Ttrig = 17;     // index of the trigger time
} // namespace R3B::Musli
