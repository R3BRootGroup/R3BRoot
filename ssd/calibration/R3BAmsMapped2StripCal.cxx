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

// -------------------------------------------------------------------------
// -----         R3BAmsMapped2StripCal source file                     -----
// -----             Created 29/05/18  by J.L. Rodriguez-Sanchez       -----
// -------------------------------------------------------------------------

// AMS headers
#include "R3BAmsMapped2StripCal.h"
#include "R3BAmsLayout.h"
#include "R3BAmsMappedData.h"
#include "R3BAmsStripCalData.h"
#include "R3BAmsStripCalPar.h"
#include "R3BLogger.h"

// Fair headers
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// R3BAmsMapped2StripCal: Default Constructor --------------------------
R3BAmsMapped2StripCal::R3BAmsMapped2StripCal()
    : R3BAmsMapped2StripCal("R3B AMS Calibrator", 1)
{
}

// R3BAmsMapped2StripCal: Standard Constructor --------------------------
R3BAmsMapped2StripCal::R3BAmsMapped2StripCal(const TString& name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

// Virtual R3BAmsMapped2StripCal: Destructor
R3BAmsMapped2StripCal::~R3BAmsMapped2StripCal() = default;

void R3BAmsMapped2StripCal::SetParContainers()
{
    // Parameter Container
    // Reading amsStripCalPar from FairRuntimeDb
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fCal_Par = dynamic_cast<R3BAmsStripCalPar*>(rtdb->getContainer("amsStripCalPar"));
    if (!fCal_Par)
    {
        R3BLOG(error, "Couldn't get handle on amsStripCalPar container");
    }
    else
    {
        R3BLOG(info, "amsStripCalPar container open");
    }
}

void R3BAmsMapped2StripCal::SetParameter()
{
    //--- Parameter Container ---
    fNumDets = fCal_Par->GetNumDets();            // Number of Detectors
    fNumStrips = fCal_Par->GetNumStrips();        // Number of Strips
    fNumStripsS = fCal_Par->GetNumStripsS();      // Number of Strips S-side
    fNumParams = fCal_Par->GetNumParametersFit(); // Number of Parameters
    fCalParams = fCal_Par->GetStripCalParams();   // Array with the Cal parameters

    R3BLOG(info, "Nb detectors: " << fNumDets);
    R3BLOG(info, "Nb strips: " << fNumStrips);
    R3BLOG(info, "Nb strips S-side: " << fNumStripsS);
    R3BLOG(info, "Nb strips K-side: " << fCal_Par->GetNumStripsK());
    R3BLOG(info, "Nb parameters from pedestal fit: " << fNumParams);

    // Count the number of dead strips per AMS detector
    for (Int_t d = 0; d < fNumDets; d++)
    {
        Int_t numdeadstrips = 0;
        for (Int_t i = 0; i < fNumStrips; i++)
        {
            if (fCalParams->GetAt(fNumParams * (i + fNumStrips * d) + 1) == -1)
            {
                numdeadstrips++;
            }
        }
        R3BLOG(info, "Nb of dead strips in AMS detector " << d << ": " << numdeadstrips);
    }
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BAmsMapped2StripCal::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(error, "FairRootManager not found");
        return kFATAL;
    }

    if (!fCal_Par)
    {
        R3BLOG(error, "amsStripCalPar container not found");
        return kFATAL;
    }

    fAmsMappedDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("AmsMappedData"));
    if (!fAmsMappedDataCA)
    {
        R3BLOG(error, "AmsMappedData not found");
        return kFATAL;
    }

    // OUTPUT DATA
    // Calibrated data
    fAmsStripCalDataCA = std::make_unique<TClonesArray>("R3BAmsStripCalData");
    rootManager->Register("AmsStripCalData", "AMS strip Cal", fAmsStripCalDataCA.get(), !fOnline);

    SetParameter();
    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BAmsMapped2StripCal::ReInit()
{
    SetParContainers();
    SetParameter();
    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BAmsMapped2StripCal::Exec(Option_t* /*option*/)
{
    // Reset entries in output arrays, local arrays
    Reset();

    // Reading the Input -- Mapped Data --
    const auto nHits = fAmsMappedDataCA->GetEntriesFast();
    R3BLOG_IF(warn, nHits > 0 && nHits != fNumStrips * fNumDets, "nHits!=NumStrips*NumDets");

    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* mappedData = dynamic_cast<const R3BAmsMappedData*>(fAmsMappedDataCA->At(i));
        if (!mappedData)
        {
            continue;
        }

        const auto detId = mappedData->GetDetectorId();
        const auto stripId = mappedData->GetStripId();
        if (!R3B::Ams::IsInRange(detId, fNumDets) || !R3B::Ams::IsInRange(stripId, fNumStrips))
        {
            R3BLOG(warn, "Strip " << stripId << " of the detector " << detId << " is not in the parameters");
            continue;
        }

        const Double_t pedestal = fCalParams->GetAt(fNumParams * (stripId + detId * fNumStrips) + 1);
        const Double_t sigma = fCalParams->GetAt(fNumParams * (stripId + detId * fNumStrips) + 2);

        // The mean value of the pedestal plus fTimesSigma times its sigma is subtracted from the energy of the strip.
        // We accept the hit if the result is positive and the strip is not dead
        const Double_t energy = mappedData->GetEnergy() - pedestal - fTimesSigma * sigma;
        if (energy > 0. && pedestal != -1)
        {
            const bool isSideS = stripId < fNumStripsS;
            AddCalData(
                detId, isSideS ? R3B::Ams::SideS : R3B::Ams::SideK, isSideS ? stripId : stripId - fNumStripsS, energy);
        }
    }
}

// -----   Public method Reset   ------------------------------------------------
void R3BAmsMapped2StripCal::Reset()
{
    R3BLOG(debug1, "Clearing StripCalData Structure");
    if (fAmsStripCalDataCA)
    {
        fAmsStripCalDataCA->Clear();
    }
}

// -----   Private method AddCalData  --------------------------------------------
R3BAmsStripCalData* R3BAmsMapped2StripCal::AddCalData(Int_t detid, Int_t sideid, Int_t stripid, Double_t energy)
{
    // It fills the R3BAmsStripCalData
    auto& clref = *fAmsStripCalDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BAmsStripCalData(detid, sideid, stripid, energy);
}

ClassImp(R3BAmsMapped2StripCal)
