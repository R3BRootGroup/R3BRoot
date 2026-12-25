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
// -----                  R3BMusicLayout                  -----
// -----    Created 25/12/26 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------

// ----------------------------------------------------------------------
// Layout of the MUSIC signals, shared by all the tasks
//
//   anode 1..8 : energy and time of the anodes (width 50 mm)
//   anode 9    : Tref, only time and at MAPPED level
//   anode 10   : trigger, only time and at MAPPED level
//
// The anodes are 1-based in the data classes, both for real data and simulation, and 0-based here.
// ----------------------------------------------------------------------

#pragma once

#include "R3BLogger.h"

namespace R3B::Music
{
    inline constexpr int NbAnodes = 8;
    inline constexpr int NbAnodesRef = 2; // 1 anode for TREF + 1 for trigger
    inline constexpr int NbSignals = NbAnodes + NbAnodesRef;
    inline constexpr int Tref = NbAnodes;
    inline constexpr int Ttrig = NbAnodes + 1;

    // Checks the number of the anode in the data: from 1 to nbSignals
    inline bool IsValidAnode(int anode, int nbSignals)
    {
        R3BLOG_IF(
            error, anode == 0, "Anode 0 found: this file was written with the old numbering (from 0), create it again");
        R3BLOG_IF(warn, anode > nbSignals, "Anode id is " << anode);
        return anode > 0 && anode <= nbSignals;
    }
} // namespace R3B::Music
