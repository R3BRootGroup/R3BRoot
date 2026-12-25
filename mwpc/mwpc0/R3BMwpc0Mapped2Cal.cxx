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

// ---------------------------------------------------------------
// -----         R3BMwpc0Mapped2Cal source file              -----
// -----    Created 07/10/19 by J.L. Rodriguez-Sanchez       -----
// ---------------------------------------------------------------

// R3B headers
#include "R3BMwpc0Mapped2Cal.h"
#include "R3BLogger.h"
#include "R3BMwpc0CalPar.h"
#include "R3BMwpcCalData.h"
#include "R3BMwpcMappedData.h"
#include "R3BMwpcPedestals.h"

// FAIR headers
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// R3BMwpc0Mapped2Cal: Default Constructor --------------------------
R3BMwpc0Mapped2Cal::R3BMwpc0Mapped2Cal()
    : R3BMwpc0Mapped2Cal("R3BMwpc0Mapped2Cal", 1)
{
}

// R3BMwpc0Mapped2Cal: Standard Constructor --------------------------
R3BMwpc0Mapped2Cal::R3BMwpc0Mapped2Cal(const std::string& name, int iVerbose)
    : FairTask(name.c_str(), iVerbose)
{
}

// R3BMwpc0Mapped2Cal: Destructor
R3BMwpc0Mapped2Cal::~R3BMwpc0Mapped2Cal() = default;

void R3BMwpc0Mapped2Cal::SetParContainers()
{
    // Parameter Container
    // Reading mwpc0CalPar from FairRuntimeDb
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fCal_Par = dynamic_cast<R3BMwpc0CalPar*>(rtdb->getContainer("mwpc0CalPar"));
    if (!fCal_Par)
    {
        R3BLOG(error, "Couldn't get handle on mwpc0CalPar container.");
    }
    else
    {
        R3BLOG(info, "mwpc0CalPar container found.");
    }
}

void R3BMwpc0Mapped2Cal::SetParameter()
{
    //--- Parameter Container ---
    fNumPadX = fCal_Par->GetNumPadsX();           // Number of Pads in X
    fNumPadY = fCal_Par->GetNumPadsY();           // Number of Pads in Y
    fNumParams = fCal_Par->GetNumParametersFit(); // Number of parameters in the Fit
    fCalParams = fCal_Par->GetPadCalParams();     // Array with the Cal parameters

    R3BLOG(info, "NumPadX: " << fNumPadX);
    R3BLOG(info, "NumPadY: " << fNumPadY);
    R3BLOG(info, "Number of fit parameters: " << fNumParams);
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BMwpc0Mapped2Cal::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    if (!fCal_Par)
    {
        R3BLOG(fatal, "mwpc0CalPar container not found");
        return kFATAL;
    }

    fMwpcMappedDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("Mwpc0MappedData"));
    if (!fMwpcMappedDataCA)
    {
        R3BLOG(fatal, "Mwpc0MappedData not found");
        return kFATAL;
    }

    // OUTPUT DATA
    // Calibrated data
    fMwpcCalDataCA = std::make_unique<TClonesArray>("R3BMwpcCalData");
    rootManager->Register("Mwpc0CalData", "MWPC0 Cal", fMwpcCalDataCA.get(), !fOnline);

    SetParameter();
    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMwpc0Mapped2Cal::ReInit()
{
    SetParContainers();
    SetParameter();
    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BMwpc0Mapped2Cal::Exec(Option_t* /*option*/)
{
    // Reset entries in the output array
    Reset();

    // Reading the Input -- Mapped Data --
    const auto nHits = fMwpcMappedDataCA->GetEntriesFast();
    R3BLOG_IF(warn, nHits > fNumPadX + fNumPadY, "nHits>(NumPadX+NumPadY)");

    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* mappedData = dynamic_cast<const R3BMwpcMappedData*>(fMwpcMappedDataCA->At(i));
        if (!mappedData)
        {
            continue;
        }

        const auto plane = static_cast<Int_t>(mappedData->GetPlane());
        const auto pad = static_cast<Int_t>(mappedData->GetPad());
        const auto index = R3B::Mwpc::GetPadIndex(plane, pad - 1, fNumPadX, false);
        if (index < 0)
        {
            R3BLOG(error, "Plane " << plane << " and pad " << pad << " do not exist in MWPC0");
            continue;
        }

        const auto pedestal = static_cast<Float_t>(fCalParams->GetAt(index * fNumParams));
        const Float_t charge = mappedData->GetQ() - pedestal;

        // We accept the hit if the charge is larger than zero
        if (charge > 0)
        {
            AddCalData(plane, pad, charge);
        }
    }
}

// -----   Public method Reset   ------------------------------------------------
void R3BMwpc0Mapped2Cal::Reset()
{
    R3BLOG(debug1, "Clearing Mwpc0CalData Structure");
    if (fMwpcCalDataCA)
    {
        fMwpcCalDataCA->Clear();
    }
}

// -----   Private method AddCalData  --------------------------------------------
R3BMwpcCalData* R3BMwpc0Mapped2Cal::AddCalData(Int_t plane, Int_t pad, Float_t charge)
{
    // It fills the R3BMwpcCalData
    auto& clref = *fMwpcCalDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BMwpcCalData(plane, pad, charge);
}

ClassImp(R3BMwpc0Mapped2Cal)
