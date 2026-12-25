/******************************************************************************
 *   Copyright (C) 2022 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2022-2026 Members of R3B Collaboration                     *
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
// Reconstruction of two fragments in MWPC1 and MWPC2 (experiment s455)
// Original method created on 17/06/22 by A. Graña-Gonzalez
// ----------------------------------------------------------------------

#pragma once

#include "R3BMwpcCalData.h"
#include "R3BMwpcGeometry.h"
#include "R3BMwpcPlane.h"

#include <TClonesArray.h>

#include <array>
#include <optional>

namespace R3B::Mwpc
{
    struct Fragment
    {
        double x = 0.;
        double y = 0.;
        int plane = 0; // Xdown or Xup
    };

    // Returns the positions of the two fragments, if there are charges in X and Y
    inline std::optional<std::array<Fragment, 2>> FindTwoFragments(const TClonesArray& calItems, const Geometry& geo)
    {
        constexpr double NotFound = -1000.;
        constexpr double MinCharge = 10.;

        Plane<int, int> planeXdown(geo.nbPadsX);
        Plane<int, int> planeXup(geo.nbPadsX);
        Plane<int> planeY(geo.nbPadsY);
        for (int i = 0; i < calItems.GetEntriesFast(); i++)
        {
            const auto* calData = dynamic_cast<const R3BMwpcCalData*>(calItems.At(i));
            if (!calData)
            {
                continue;
            }
            const auto pad = static_cast<int>(calData->GetPad()) - 1;
            switch (calData->GetPlane())
            {
                case PlaneX:
                    planeXdown.SetCharge(pad, calData->GetQ());
                    break;
                case PlaneXup:
                    planeXup.SetCharge(pad, calData->GetQ());
                    break;
                case PlaneY:
                    planeY.SetCharge(pad, calData->GetQ());
                    break;
                default:
                    break;
            }
        }

        if ((planeXdown.IsEmpty() && planeXup.IsEmpty()) || planeY.IsEmpty())
        {
            return std::nullopt;
        }

        std::array<Fragment, 2> fragments{};

        // --- Positions in X: each fragment can be in any of the two planes
        const auto setX = [&geo](Fragment& fragment, const auto& plane, int planeId)
        {
            fragment.plane = planeId;
            fragment.x = NotFound;
            if (plane.GetMax() > MinCharge && plane.HasNeighbours())
            {
                fragment.x = GetPositionX(geo, plane.GetPadMax(), GetOffset(plane, geo.padWidthX));
            }
        };

        planeXdown.FindMax();
        planeXup.FindMax();
        const bool isFirstDown = planeXdown.GetMax() > planeXup.GetMax();
        const bool isFirstUp = planeXup.GetMax() > planeXdown.GetMax();
        if ((isFirstDown || isFirstUp) && !planeXdown.IsLastPad() && !planeXup.IsLastPad())
        {
            if (isFirstDown)
            {
                setX(fragments[0], planeXdown, PlaneX);
                planeXdown.FindNextMax();
            }
            else
            {
                setX(fragments[0], planeXup, PlaneXup);
                planeXup.FindNextMax();
            }

            if (planeXdown.GetMax() > planeXup.GetMax() && !planeXdown.IsLastPad())
            {
                setX(fragments[1], planeXdown, PlaneX);
            }
            else if (planeXup.GetMax() > planeXdown.GetMax() && !planeXup.IsLastPad())
            {
                setX(fragments[1], planeXup, PlaneXup);
            }
        }

        // --- Positions in Y: the two fragments are in the same plane
        const auto setY = [&geo](Fragment& fragment, const auto& plane)
        {
            if (plane.IsLastPad())
            {
                return;
            }
            fragment.y = NotFound;
            if (plane.GetMax() > MinCharge)
            {
                // center of the pad if there are no charges in its neighbours
                const auto offset = plane.HasNeighbours() ? GetOffset(plane, geo.padWidthY) : 0.;
                fragment.y = GetPositionY(geo, plane.GetPadMax(), offset);
            }
        };

        planeY.FindMax();
        setY(fragments[0], planeY);
        planeY.FindNextMax();
        setY(fragments[1], planeY);

        return fragments;
    }
} // namespace R3B::Mwpc
