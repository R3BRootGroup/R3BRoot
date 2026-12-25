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

// ------------------------------------------------------------------------
// -----                    R3BMwpc1Cal2Hit source file               -----
// -----                  Created 06/10/19 by J.L. Rodriguez-Sanchez  -----
// -----                  s455 method 17/06/22 by Antia GG            -----
// ------------------------------------------------------------------------

// MWPC headers
#include "R3BMwpc1Cal2Hit.h"
#include "R3BEventHeader.h"
#include "R3BLogger.h"
#include "R3BMwpcCalData.h"
#include "R3BMwpcFragments.h"
#include "R3BMwpcGeometry.h"
#include "R3BMwpcHitData.h"
#include "R3BMwpcPlane.h"

// Fair headers
#include <FairRootManager.h>

namespace
{
    constexpr int S522 = 522;
    constexpr int S509 = 509;

    // Position in Y from the center of gravity of the pad with the maximum charge and its neighbours
    double GetPositionYCoG(const R3B::Mwpc::Geometry& geo, const R3B::Mwpc::Plane<int>& plane)
    {
        const auto getPosition = [&geo](int pad) { return R3B::Mwpc::GetPositionY(geo, pad, 0.); };
        const auto pad = plane.GetPadMax();
        const auto qmax = plane.GetMax();
        const auto qdown = plane.GetPrevious();
        const auto qup = plane.GetNext();
        return (getPosition(pad - 1) * qdown + getPosition(pad) * qmax + getPosition(pad + 1) * qup) /
               (qmax + qdown + qup);
    }
} // namespace

// R3BMwpc1Cal2Hit: Default Constructor --------------------------
R3BMwpc1Cal2Hit::R3BMwpc1Cal2Hit()
    : R3BMwpc1Cal2Hit("R3BMwpc1Cal2Hit", 1)
{
}

// R3BMwpc1Cal2Hit: Standard Constructor --------------------------
R3BMwpc1Cal2Hit::R3BMwpc1Cal2Hit(const char* name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

// R3BMwpc1Cal2Hit: Destructor
R3BMwpc1Cal2Hit::~R3BMwpc1Cal2Hit() = default;

// -----   Public method Init   --------------------------------------------
InitStatus R3BMwpc1Cal2Hit::Init()
{
    R3BLOG(info, "");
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

    // INPUT DATA - Cal data
    fMwpcCalDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("Mwpc1CalData"));
    if (!fMwpcCalDataCA)
    {
        R3BLOG(fatal, "Mwpc1CalData not found");
        return kFATAL;
    }

    // OUTPUT DATA - Hit data
    fMwpcHitDataCA = std::make_unique<TClonesArray>("R3BMwpcHitData");
    rootManager->Register("Mwpc1HitData", "MWPC1 Hit", fMwpcHitDataCA.get(), !fOnline);
    Reset();
    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMwpc1Cal2Hit::ReInit() { return kSUCCESS; }

// -----   Public method Execution   --------------------------------------------
void R3BMwpc1Cal2Hit::Exec(Option_t* /*option*/)
{
    // Reset entries in the output array
    Reset();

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
void R3BMwpc1Cal2Hit::S467()
{
    using namespace R3B::Mwpc;
    constexpr auto geo = Mwpc1;

    // Reading the Input -- Cal Data --
    Plane<int> planeX(geo.nbPadsX); // Xup+Xdown
    Plane<int> planeY(geo.nbPadsY);
    const auto nHits = fMwpcCalDataCA->GetEntriesFast();
    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* calData = dynamic_cast<const R3BMwpcCalData*>(fMwpcCalDataCA->At(i));
        if (!calData)
        {
            continue;
        }
        const auto pad = static_cast<Int_t>(calData->GetPad()) - 1; // From 0 to 63 for X down and up

        // FIXME: in November this should be OK!
        if (calData->GetPlane() == PlaneX || calData->GetPlane() == PlaneXup)
        {
            planeX.AddCharge(pad, calData->GetQ());
        }
        else if (calData->GetPlane() == PlaneY)
        {
            planeY.SetCharge(pad, calData->GetQ());
        }
    }

    // Add Hit data ----
    const auto isGood = [](const auto& plane) { return plane.GetPadMax() > 1 && !plane.IsLastPad(); };
    if (isGood(planeX) && isGood(planeY))
    {
        // The position is NaN if the neighbours of the pad with the maximum charge have no charge
        const auto x = GetPositionX(geo, planeX.GetPadMax(), GetOffset(planeX, geo.padWidthX));

        // TODO: check if systematic statistics loss is experiment specific, put general solution if not
        const auto headerExpId = fHeader ? fHeader->GetExpId() : 0;
        const auto y = (headerExpId == S522 || headerExpId == S509)
                           ? GetPositionYCoG(geo, planeY)
                           : GetPositionY(geo, planeY.GetPadMax(), GetOffset(planeY, geo.padWidthY));
        AddHitData(x, y);
    }
}

// -----   Private method s455       --------------------------------------------
void R3BMwpc1Cal2Hit::S455()
{
    const auto fragments = R3B::Mwpc::FindTwoFragments(*fMwpcCalDataCA, R3B::Mwpc::Mwpc1);
    if (!fragments)
    {
        return;
    }
    for (const auto& fragment : *fragments)
    {
        AddHitData(fragment.x, fragment.y, fragment.plane);
    }
}

// -----   Public method Reset   ------------------------------------------------
void R3BMwpc1Cal2Hit::Reset()
{
    R3BLOG(debug1, "Clearing Mwpc1HitData Structure");
    if (fMwpcHitDataCA)
    {
        fMwpcHitDataCA->Clear();
    }
}

// -----   Private method AddHitData  --------------------------------------------
R3BMwpcHitData* R3BMwpc1Cal2Hit::AddHitData(Double_t x, Double_t y, Int_t plane)
{
    // It fills the R3BMwpcHitData
    auto& clref = *fMwpcHitDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BMwpcHitData(x, y, plane);
}

ClassImp(R3BMwpc1Cal2Hit)
