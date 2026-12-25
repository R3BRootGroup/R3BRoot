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

// ----------------------------------------------------------------
// -----         R3BMwpc0Cal2Hit source file                  -----
// -----     Created 09/10/19 by J.L. Rodriguez-Sanchez       -----
// ----------------------------------------------------------------

// R3B headers
#include "R3BMwpc0Cal2Hit.h"
#include "R3BLogger.h"
#include "R3BMwpcCalData.h"
#include "R3BMwpcGeometry.h"
#include "R3BMwpcHitData.h"
#include "R3BMwpcPlane.h"

// FAIR headers
#include <FairRootManager.h>

// R3BMwpc0Cal2Hit: Default Constructor --------------------------
R3BMwpc0Cal2Hit::R3BMwpc0Cal2Hit()
    : R3BMwpc0Cal2Hit("R3BMwpc0Cal2Hit", 1)
{
}

// R3BMwpc0Cal2Hit: Standard Constructor --------------------------
R3BMwpc0Cal2Hit::R3BMwpc0Cal2Hit(const std::string& name, int iVerbose)
    : FairTask(name.c_str(), iVerbose)
{
}

// R3BMwpc0Cal2Hit: Destructor
R3BMwpc0Cal2Hit::~R3BMwpc0Cal2Hit() = default;

// -----   Public method Init   --------------------------------------------
InitStatus R3BMwpc0Cal2Hit::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    fMwpcCalDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("Mwpc0CalData"));
    if (!fMwpcCalDataCA)
    {
        R3BLOG(fatal, "Mwpc0CalData not found");
        return kFATAL;
    }

    // OUTPUT DATA
    // Hit data
    fMwpcHitDataCA = std::make_unique<TClonesArray>("R3BMwpcHitData");
    rootManager->Register("Mwpc0HitData", "MWPC0 Hit", fMwpcHitDataCA.get(), !fOnline);

    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMwpc0Cal2Hit::ReInit() { return kSUCCESS; }

// -----   Public method Execution   --------------------------------------------
void R3BMwpc0Cal2Hit::Exec(Option_t* /*option*/)
{
    using namespace R3B::Mwpc;
    constexpr auto geo = Mwpc0;

    // Reset entries in the output array
    Reset();

    // Reading the Input -- Cal Data --
    Plane<int> planeX(geo.nbPadsX);
    Plane<int> planeY(geo.nbPadsY);
    const auto nHits = fMwpcCalDataCA->GetEntriesFast();
    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* calData = dynamic_cast<const R3BMwpcCalData*>(fMwpcCalDataCA->At(i));
        if (!calData)
        {
            continue;
        }
        const auto pad = static_cast<Int_t>(calData->GetPad()) - 1;
        if (calData->GetPlane() == PlaneX)
        {
            planeX.SetCharge(pad, calData->GetQ());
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
        AddHitData(GetPositionX(geo, planeX.GetPadMax(), GetOffset(planeX, geo.padWidthX)),
                   GetPositionY(geo, planeY.GetPadMax(), GetOffset(planeY, geo.padWidthY)));
    }
}

// -----   Public method Reset   ------------------------------------------------
void R3BMwpc0Cal2Hit::Reset()
{
    R3BLOG(debug1, "Clearing Mwpc0HitData Structure");
    if (fMwpcHitDataCA)
    {
        fMwpcHitDataCA->Clear();
    }
}

// -----   Private method AddHitData  --------------------------------------------
R3BMwpcHitData* R3BMwpc0Cal2Hit::AddHitData(Double_t x, Double_t y)
{
    // It fills the R3BMwpcHitData
    auto& clref = *fMwpcHitDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BMwpcHitData(x, y);
}

ClassImp(R3BMwpc0Cal2Hit)
