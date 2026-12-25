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
// Planes, geometry and position formulas shared by the MWPC tasks
// ----------------------------------------------------------------------

// ------------------------------------------------------------
// -----                  R3BMwpcGeometry                 -----
// -----    Created 25/12/26 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------

#pragma once

#include <TMath.h>

namespace R3B::Mwpc
{
    // Planes in the data classes (1-based)
    inline constexpr int PlaneX = 1;   // X plane of MWPC0 and MWPC3, Xdown plane of MWPC1 and MWPC2
    inline constexpr int PlaneXup = 2; // Only for MWPC1 and MWPC2
    inline constexpr int PlaneY = 3;

    struct Geometry
    {
        int nbPadsX;
        int nbPadsY;
        double sizeX;     // Detector size in X (mm)
        double sizeY;     // Detector size in Y (mm)
        double padWidthX; // Pad width in X (mm)
        double padWidthY; // Pad width in Y (mm)
    };

    inline constexpr Geometry Mwpc0{ 64, 64, 200., 200., 3.125, 3.125 };
    inline constexpr Geometry Mwpc1{ 64, 40, 200., 200., 3.125, 5. };
    inline constexpr Geometry Mwpc2{ 64, 40, 200., 200., 3.125, 5. };
    inline constexpr Geometry Mwpc3{ 288, 120, 900., 600., 3.125, 5. };

    // Distance to the center of the pad with the maximum charge, from the charges of its neighbours.
    // The charge distribution is described by a squared hyperbolic secant
    inline double GetOffset(double qmax, double qprevious, double qnext, double padWidth)
    {
        const double ratioPrevious = TMath::Sqrt(qmax / qprevious);
        const double ratioNext = TMath::Sqrt(qmax / qnext);
        const double a3 = TMath::Pi() * padWidth / TMath::ACosH(0.5 * (ratioPrevious + ratioNext));
        return (a3 / TMath::Pi()) *
               TMath::ATanH((ratioPrevious - ratioNext) / (2 * TMath::SinH(TMath::Pi() * padWidth / a3)));
    }

    // Position of a hit from the pad with the maximum charge (0-based) and its offset.
    // In X left is positive and right negative
    inline double GetPositionX(const Geometry& geo, int padmax, double offset)
    {
        return -1. * padmax * geo.padWidthX + (geo.sizeX / 2) - (geo.padWidthX / 2) - offset;
    }

    inline double GetPositionY(const Geometry& geo, int padmax, double offset)
    {
        return padmax * geo.padWidthY - (geo.sizeY / 2) + (geo.padWidthY / 2) + offset;
    }
} // namespace R3B::Mwpc
