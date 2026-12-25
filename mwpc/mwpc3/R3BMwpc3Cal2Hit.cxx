/******************************************************************************
 *   Copyright (C) 2019 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2019-2026 Members of R3B Collaboration                     *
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
// -----                        R3BMwpc3Cal2Hit                     -----
// -----             Created 14/10/19 by G. García Jiménez          -----
// -----     by modifying J.L. Rodriguez-Sanchez classes for MWPC3  -----
// -----               s455 method 17/06/22 by Antia GG             -----
// ----------------------------------------------------------------------

// MWPC headers
#include "R3BMwpc3Cal2Hit.h"
#include "R3BEventHeader.h"
#include "R3BLogger.h"
#include "R3BMwpcCalData.h"
#include "R3BMwpcGeometry.h"
#include "R3BMwpcHitData.h"
#include "R3BMwpcPlane.h"
#include "R3BSofTofWHitData.h"

// Fair headers
#include <FairRootManager.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

using namespace R3B::Mwpc;

namespace
{
    constexpr auto Geo = Mwpc3;

    struct Planes
    {
        Plane<double> x{ Geo.nbPadsX };
        Plane<double> y{ Geo.nbPadsY };
    };

    Planes ReadCalData(const TClonesArray& items)
    {
        Planes planes;
        for (Int_t i = 0; i < items.GetEntriesFast(); i++)
        {
            const auto* calData = dynamic_cast<const R3BMwpcCalData*>(items.At(i));
            if (!calData)
            {
                continue;
            }
            const auto pad = static_cast<Int_t>(calData->GetPad()) - 1;
            if (calData->GetPlane() == PlaneX)
            {
                planes.x.SetCharge(pad, calData->GetQ());
            }
            else if (calData->GetPlane() == PlaneY)
            {
                planes.y.SetCharge(pad, calData->GetQ());
            }
        }
        return planes;
    }

    using PadCharge = std::pair<int, int>; // pad (0-based) and charge

    // Pad with the maximum charge and charges of the previous and next pads with signal
    struct Cluster
    {
        int padmax = 0;
        int qmax = 0;
        int qprevious = 0;
        int qnext = 0;

        [[nodiscard]] bool IsGood(int nbPads) const
        {
            return padmax > 0 && padmax + 1 < nbPads && qmax > 0 && qprevious > 0 && qnext > 0;
        }
    };

    // Looks for clusters of three pads around the maximum charge. The three pads are removed to find
    // the next cluster. The pads have to be sorted by number
    std::vector<Cluster> FindClusters(std::vector<PadCharge> pads)
    {
        const auto findMax = [&pads]
        {
            return std::max_element(
                pads.begin(), pads.end(), [](const auto& lhs, const auto& rhs) { return lhs.second < rhs.second; });
        };

        std::vector<Cluster> clusters;
        const auto threshold = std::max(0.2 * findMax()->second, 500.);
        while (pads.size() > 3)
        {
            const auto max = findMax();
            if (max->second <= threshold)
            {
                break;
            }

            auto first = max;
            auto last = std::next(max);
            Cluster cluster{ max->first, max->second };
            if (max != pads.begin())
            {
                first = std::prev(max);
                cluster.qprevious = first->second;
            }
            if (last != pads.end())
            {
                cluster.qnext = last->second;
                ++last;
            }
            clusters.push_back(cluster);
            pads.erase(first, last);
        }
        return clusters;
    }
} // namespace

/* ---- R3BMwpc3Cal2Hit: Default Constructor ---- */
R3BMwpc3Cal2Hit::R3BMwpc3Cal2Hit()
    : R3BMwpc3Cal2Hit("R3BMwpc3Cal2Hit", 1)
{
}

/* ---- R3BMwpc3Cal2Hit: Standard Constructor ---- */
R3BMwpc3Cal2Hit::R3BMwpc3Cal2Hit(const char* name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

/* ---- R3BMwpc3Cal2Hit: Destructor ---- */
R3BMwpc3Cal2Hit::~R3BMwpc3Cal2Hit() = default;

/* ---- Public method Init   ---- */
InitStatus R3BMwpc3Cal2Hit::Init()
{
    R3BLOG(info, "");
    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    fHeader = dynamic_cast<R3BEventHeader*>(rootManager->GetObject("EventHeader."));
    if (!fHeader)
    {
        fHeader = dynamic_cast<R3BEventHeader*>(rootManager->GetObject("R3BEventHeader"));
    }
    R3BLOG_IF(warn, !fHeader, "EventHeader. not found");

    fMwpcCalDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("Mwpc3CalData"));
    if (!fMwpcCalDataCA)
    {
        R3BLOG(fatal, "Mwpc3CalData not found");
        return kFATAL;
    }

    fTofWallHitDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("TofWHitData"));
    fTofWallMatching = (fTofWallHitDataCA != nullptr);

    // OUTPUT DATA
    // Hit data
    fMwpcHitDataCA = std::make_unique<TClonesArray>("R3BMwpcHitData");
    rootManager->Register("Mwpc3HitData", "MWPC3 Hit", fMwpcHitDataCA.get(), !fOnline);
    return kSUCCESS;
}

/* ----   Public method ReInit   ---- */
InitStatus R3BMwpc3Cal2Hit::ReInit() { return kSUCCESS; }

/* ----   Public method Execution   ---- */
void R3BMwpc3Cal2Hit::Exec(Option_t* /*option*/)
{
    // Reset entries in the output array
    Reset();

    if (fTofWallMatching)
    {
        ReconstructHitWithTofWallMatching();
        return;
    }

    // At the moment we will use the expid to select the reconstruction
    // this should be changed in the future because expid is not necessary
    const auto headerExpId = fHeader ? fHeader->GetExpId() : 0;
    const auto expId = fExpId != 0 ? fExpId : headerExpId;
    if (expId == 455)
    {
        S455();
    }
    else
    {
        S467();
    }
}

// -----   Private method s467       --------------------------------------------
void R3BMwpc3Cal2Hit::S467()
{
    // Reading the Input -- Cal Data --
    const auto [planeX, planeY] = ReadCalData(*fMwpcCalDataCA);

    // Add Hit data ----
    const auto isGood = [](const auto& plane) { return plane.GetPadMax() > 0 && !plane.IsLastPad(); };
    if (isGood(planeX) && isGood(planeY))
    {
        // The position is NaN if the neighbours of the pad with the maximum charge have no charge
        AddHitData(GetPositionX(Geo, planeX.GetPadMax(), GetOffset(planeX, Geo.padWidthX)),
                   GetPositionY(Geo, planeY.GetPadMax(), GetOffset(planeY, Geo.padWidthY)));
    }
}

// -----   Private method s455       --------------------------------------------
void R3BMwpc3Cal2Hit::S455()
{
    constexpr double NotFound = -1000.;
    constexpr double MinCharge = 10.;

    // Reading the Input -- Cal Data --
    auto [planeX, planeY] = ReadCalData(*fMwpcCalDataCA);
    if (planeX.IsEmpty() || planeY.IsEmpty())
    {
        return;
    }

    const auto addFragment = [this](const auto& x, const auto& y)
    {
        if (x.IsLastPad() || y.IsLastPad())
        {
            return;
        }
        const auto isGood = [](const auto& plane) { return plane.GetMax() > MinCharge && plane.HasNeighbours(); };
        AddHitData(isGood(x) ? GetPositionX(Geo, x.GetPadMax(), GetOffset(x, Geo.padWidthX)) : NotFound,
                   isGood(y) ? GetPositionY(Geo, y.GetPadMax(), GetOffset(y, Geo.padWidthY)) : NotFound);
    };

    // First fragment
    planeX.FindMax();
    planeY.FindMax();
    addFragment(planeX, planeY);

    // Second fragment
    planeX.FindNextMax();
    planeY.FindNextMax();
    addFragment(planeX, planeY);
}

/* ---- Identifying cluster and matching good hits using the tofwall information ---- */
void R3BMwpc3Cal2Hit::ReconstructHitWithTofWallMatching()
{
    // Getting Position information from tof wall
    std::vector<double> twX;
    std::vector<double> twY;
    for (Int_t i = 0; i < fTofWallHitDataCA->GetEntriesFast(); i++)
    {
        if (const auto* twHitData = dynamic_cast<const R3BSofTofWHitData*>(fTofWallHitDataCA->At(i)))
        {
            twX.push_back(twHitData->GetX());
            twY.push_back(twHitData->GetY());
        }
    }
    if (twX.empty())
    {
        return;
    }

    // Getting Position information from mwpc3
    std::vector<PadCharge> padsX;
    std::vector<PadCharge> padsY;
    for (Int_t i = 0; i < fMwpcCalDataCA->GetEntriesFast(); i++)
    {
        const auto* calData = dynamic_cast<const R3BMwpcCalData*>(fMwpcCalDataCA->At(i));
        if (!calData)
        {
            continue;
        }
        const PadCharge pad{ static_cast<int>(calData->GetPad()) - 1, static_cast<int>(calData->GetQ()) };
        if (calData->GetPlane() == PlaneX)
        {
            padsX.push_back(pad);
        }
        else if (calData->GetPlane() == PlaneY)
        {
            padsY.push_back(pad);
        }
    }
    if (padsX.empty() || padsY.empty())
    {
        return;
    }

    // sorting with increasing pad number
    std::sort(padsX.begin(), padsX.end());
    std::sort(padsY.begin(), padsY.end());

    std::vector<double> xpos;
    for (const auto& cluster : FindClusters(padsX))
    {
        if (cluster.IsGood(Geo.nbPadsX))
        {
            const auto offset = GetOffset(cluster.qmax, cluster.qprevious, cluster.qnext, Geo.padWidthX);
            xpos.push_back(GetPositionX(Geo, cluster.padmax, offset));
        }
    }

    std::vector<double> ypos;
    for (const auto& cluster : FindClusters(padsY))
    {
        if (cluster.IsGood(Geo.nbPadsY))
        {
            const auto offset = GetOffset(cluster.qmax, cluster.qprevious, cluster.qnext, Geo.padWidthY);
            ypos.push_back(GetPositionY(Geo, cluster.padmax, offset));
        }
    }

    TofWallMatching(twX, twY, xpos, ypos);
}

/* ---- Matching position with the tofwall ---- */
void R3BMwpc3Cal2Hit::TofWallMatching(const std::vector<double>& twx,
                                      const std::vector<double>& twy,
                                      const std::vector<double>& mwpcx,
                                      const std::vector<double>& mwpcy)
{
    // Maximum distances between the tofwall and the mwpc (mm)
    constexpr double maxDistanceX = 12.5;
    constexpr double maxDistanceY = 10.;

    const auto findMatches = [](const std::vector<double>& tofwall, const std::vector<double>& mwpc, double maxDistance)
    {
        std::vector<double> matches;
        for (const auto tofpos : tofwall)
        {
            std::copy_if(mwpc.begin(),
                         mwpc.end(),
                         std::back_inserter(matches),
                         [&](double pos) { return std::abs(pos - tofpos) < maxDistance; });
        }
        return matches;
    };

    const auto xpos = findMatches(twx, mwpcx, maxDistanceX);
    const auto ypos = findMatches(twy, mwpcy, maxDistanceY);
    if (xpos.size() == 2 && ypos.size() == 2)
    {
        AddHitData(xpos[0], ypos[0]);
        AddHitData(xpos[1], ypos[1]);
    }
}

/* ----   Public method Reset  ---- */
void R3BMwpc3Cal2Hit::Reset()
{
    R3BLOG(debug1, "Clearing Mwpc3HitData Structure");
    if (fMwpcHitDataCA)
    {
        fMwpcHitDataCA->Clear();
    }
}

/* ----   Private method AddHitData  ---- */
R3BMwpcHitData* R3BMwpc3Cal2Hit::AddHitData(Double_t x, Double_t y)
{
    // It fills the R3BMwpcHitData
    auto& clref = *fMwpcHitDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BMwpcHitData(x, y);
}

ClassImp(R3BMwpc3Cal2Hit)
