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

// -------------------------------------------------------------------
// -----                     R3BAmsDigitizer                     -----
// -----           Created 09/09/22 by J.L. Rodriguez-Sanchez    -----
// -------------------------------------------------------------------

#include "R3BAmsDigitizer.h"
#include "R3BAmsLayout.h"
#include "R3BAmsStripCalData.h"
#include "R3BLogger.h"
#include "R3BTraPoint.h"

#include <FairRootManager.h>

#include <map>
#include <tuple>

R3BAmsDigitizer::R3BAmsDigitizer()
    : FairTask("R3BAmsDigitizer", 0)
{
}

R3BAmsDigitizer::~R3BAmsDigitizer() = default;

InitStatus R3BAmsDigitizer::Init()
{
    R3BLOG(info, "");

    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    fPointData = dynamic_cast<TClonesArray*>(rootManager->GetObject("TraPoint"));
    if (!fPointData)
    {
        R3BLOG(fatal, "TraPoint not found");
        return kFATAL;
    }

    fCalData = std::make_unique<TClonesArray>("R3BAmsStripCalData");
    rootManager->Register("AmsStripCalData", "AmsCal", fCalData.get(), kTRUE);

    return kSUCCESS;
}

void R3BAmsDigitizer::Exec(Option_t* /*option*/)
{
    using namespace R3B::Ams;

    // Reset entries in output arrays, local arrays
    Reset();

    // Strips with signal in this event: detector, side and strip
    std::map<std::tuple<Int_t, Int_t, Int_t>, R3BAmsStripCalData*> strips;

    // Reading the Input -- Point data --
    for (Int_t i = 0; i < fPointData->GetEntriesFast(); i++)
    {
        const auto* point = dynamic_cast<const R3BTraPoint*>(fPointData->At(i));
        if (!point)
        {
            continue;
        }

        // FIXME: R3BTra numbers the detectors from 1 (or -1 if it does not know the volume), but in
        // R3BAmsStripCal2Hit they go from 0
        const auto detid = point->GetDetectorID();
        const auto copyid = point->GetDetCopyID() - 1; // 0-based
        const auto sideid = copyid < NbStripsS ? SideS : SideK;
        const auto stripid = sideid == SideS ? copyid : copyid - NbStripsS;

        auto& strip = strips[{ detid, sideid, stripid }];
        if (strip)
        {
            strip->AddMoreEnergy(point->GetEnergyLoss());
        }
        else
        {
            strip = AddCal(detid, sideid, stripid, point->GetEnergyLoss());
        }
    }
}

void R3BAmsDigitizer::Reset()
{
    R3BLOG(debug1, "Clearing StripCalData Structure");
    if (fCalData)
    {
        fCalData->Clear();
    }
}

R3BAmsStripCalData* R3BAmsDigitizer::AddCal(Int_t detid, Int_t sideid, Int_t stripid, Double_t energy)
{
    R3BLOG_IF(info,
              fVerbose > 0,
              "Adding StripCalData with unique identifier " << detid << " strip " << stripid << " side " << sideid
                                                            << " energy=" << energy);

    auto& clref = *fCalData;
    return new (clref[clref.GetEntriesFast()]) R3BAmsStripCalData(detid, sideid, stripid, energy);
}

ClassImp(R3BAmsDigitizer)
