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
// Functions shared by the simulation of the MWPCs
// ----------------------------------------------------------------------

// ------------------------------------------------------------
// -----                 R3BMwpcSimulation                -----
// -----    Created 25/12/26 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------

#pragma once

#include <TGeoManager.h>
#include <TLorentzVector.h>

#include <array>

namespace R3B::Mwpc
{
    // The exit point is in the border of the volume, so it is moved a bit backwards to be inside of it
    inline void MoveInsideVolume(TLorentzVector& position)
    {
        gGeoManager->FindNode(position.X(), position.Y(), position.Z());
        const auto* point = gGeoManager->GetCurrentPoint();
        const auto* direction = gGeoManager->GetCurrentDirection(); // it always points to the current direction

        // Get the safe distance looking backwards, and then restore the direction
        std::array<Double_t, 3> backwards{ -1 * direction[0], -1 * direction[1], -1 * direction[2] };
        gGeoManager->SetCurrentDirection(backwards.data());
        const auto safety = gGeoManager->GetSafeDistance();
        gGeoManager->SetCurrentDirection(-backwards[0], -backwards[1], -backwards[2]);

        position.SetX(point[0] - (3 * safety * direction[0]));
        position.SetY(point[1] - (3 * safety * direction[1]));
        position.SetZ(point[2] - (3 * safety * direction[2]));
    }
} // namespace R3B::Mwpc
