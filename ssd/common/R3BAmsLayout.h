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

// ------------------------------------------------------------
// -----                   R3BAmsLayout                   -----
// -----    Created 25/12/26 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------

// ----------------------------------------------------------------------
// Layout of the AMS silicon detectors, shared by all the tasks
//
//   strips    0..639  : S-side, pitch of 110 um
//   strips  640..1023 : K-side, pitch of 104 um
//
// The detectors and the strips are 0-based. At CAL level the strips start from zero in each side.
// ----------------------------------------------------------------------

#pragma once

namespace R3B::Ams
{
    inline constexpr int NbStripsS = 640;
    inline constexpr int NbStripsK = 384;
    inline constexpr int NbStrips = NbStripsS + NbStripsK;

    inline constexpr int SideS = 0;
    inline constexpr int SideK = 1;
    inline constexpr int NbSides = 2;

    inline constexpr double PitchS = 110.; // um
    inline constexpr double PitchK = 104.; // um

    // Center of the detector in each side, in mm
    inline constexpr double CenterS = 35.2;
    inline constexpr double CenterK = 19.96;

    inline constexpr bool IsInRange(int value, int size) { return value >= 0 && value < size; }
} // namespace R3B::Ams
