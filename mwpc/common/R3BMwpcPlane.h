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
// Charges measured by the pads of one plane in one event
// ----------------------------------------------------------------------

// ------------------------------------------------------------
// -----                 R3BMwpcPlane                     -----
// -----    Created 25/12/26 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------

#pragma once

#include "R3BLogger.h"
#include "R3BMwpcGeometry.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <utility>
#include <vector>

namespace R3B::Mwpc
{
    // Charge is the type used to store the charges of the pads and MaxCharge the one of the maximum charge.
    // MWPC0, MWPC1 and MWPC2 use integers for the pads, so their charges are truncated
    template <typename Charge, typename MaxCharge = double>
    class Plane
    {
      public:
        explicit Plane(int nbPads)
            : fCharges(nbPads, 0)
        {
        }

        // Stores the charge of a pad (0-based)
        void SetCharge(int pad, double charge)
        {
            if (IsInside(pad))
            {
                fCharges[pad] = static_cast<Charge>(charge);
                Update(pad, charge);
            }
        }

        // Adds the charge to the one already stored, but the maximum is given by the individual charges
        void AddCharge(int pad, double charge)
        {
            if (IsInside(pad))
            {
                fCharges[pad] = static_cast<Charge>(fCharges[pad] + charge);
                Update(pad, charge);
            }
        }

        // Charge of a pad, zero for the pads out of the plane
        [[nodiscard]] double GetCharge(int pad) const
        {
            return (pad >= 0 && pad < GetNbPads()) ? static_cast<double>(fCharges[pad]) : 0.;
        }

        [[nodiscard]] int GetNbPads() const { return static_cast<int>(fCharges.size()); }
        [[nodiscard]] bool IsEmpty() const { return fHits.empty(); }

        // Pad with the maximum charge and its neighbours
        [[nodiscard]] int GetPadMax() const { return fPadMax; }
        [[nodiscard]] MaxCharge GetMax() const { return fMax; }
        [[nodiscard]] double GetPrevious() const { return GetCharge(fPadMax - 1); }
        [[nodiscard]] double GetNext() const { return GetCharge(fPadMax + 1); }
        [[nodiscard]] bool HasNeighbours() const { return GetPrevious() > 0 && GetNext() > 0; }
        [[nodiscard]] bool IsLastPad() const { return fPadMax + 1 >= GetNbPads(); }

        // Sorts the hits by charge to find the maximum
        void FindMax()
        {
            if (IsEmpty())
            {
                return;
            }
            std::sort(
                fHits.begin(), fHits.end(), [](const auto& lhs, const auto& rhs) { return lhs.first > rhs.first; });
            fMax = static_cast<MaxCharge>(fHits.front().first);
            fPadMax = fHits.front().second;
        }

        // Finds the next maximum, without the pads around the current one
        void FindNextMax()
        {
            for (auto& [charge, pad] : fHits)
            {
                if (std::abs(pad - fPadMax) <= 3)
                {
                    charge = 0.;
                }
            }
            FindMax();
        }

      private:
        [[nodiscard]] bool IsInside(int pad) const
        {
            const bool isInside = pad >= 0 && pad < GetNbPads();
            R3BLOG_IF(warn, !isInside, "Pad " << pad + 1 << " does not exist, the plane has " << GetNbPads());
            return isInside;
        }

        void Update(int pad, double charge)
        {
            fHits.emplace_back(charge, pad);
            if (charge > fMax)
            {
                fMax = static_cast<MaxCharge>(charge);
                fPadMax = pad;
            }
        }

        std::vector<Charge> fCharges;
        std::vector<std::pair<double, int>> fHits; // charge and pad (0-based)
        MaxCharge fMax = 0;
        int fPadMax = -1;
    };

    // Distance to the center of the pad with the maximum charge, NaN if one of its neighbours has no charge
    template <typename Charge, typename MaxCharge>
    double GetOffset(const Plane<Charge, MaxCharge>& plane, double padWidth)
    {
        return plane.HasNeighbours() ? GetOffset(plane.GetMax(), plane.GetPrevious(), plane.GetNext(), padWidth)
                                     : std::numeric_limits<double>::quiet_NaN();
    }
} // namespace R3B::Mwpc
