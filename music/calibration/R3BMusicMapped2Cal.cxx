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

// ---------------------------------------------------------------------
// -----            R3BMusicMapped2Cal source file                 -----
// -----        Created 24/11/19  by J.L. Rodriguez-Sanchez        -----
// ---------------------------------------------------------------------

// Music headers
#include "R3BMusicMapped2Cal.h"
#include "R3BLogger.h"
#include "R3BMusicCalData.h"
#include "R3BMusicCalPar.h"
#include "R3BMusicMappedEvent.h"

// Fair headers
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// R3BMusicMapped2Cal: Default Constructor --------------------------
R3BMusicMapped2Cal::R3BMusicMapped2Cal()
    : R3BMusicMapped2Cal("R3BMusic Calibrator", 1)
{
}

// R3BMusicMapped2Cal: Standard Constructor --------------------------
R3BMusicMapped2Cal::R3BMusicMapped2Cal(const char* name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

// Virtual R3BMusicMapped2Cal: Destructor
R3BMusicMapped2Cal::~R3BMusicMapped2Cal() = default;

void R3BMusicMapped2Cal::SetParContainers()
{
    // Parameter Container
    // Reading musicCalPar from FairRuntimeDb
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fCal_Par = dynamic_cast<R3BMusicCalPar*>(rtdb->getContainer("musicCalPar"));
    if (!fCal_Par)
    {
        R3BLOG(error, "Couldn't get handle on musicCalPar container");
    }
    else
    {
        R3BLOG(info, "musicCalPar container open");
    }
}

void R3BMusicMapped2Cal::SetParameters()
{
    //--- Parameter Container ---
    fNumAnodes = fCal_Par->GetNumAnodes();          // Number of anodes
    fNumParams = fCal_Par->GetNumParamsEFit();      // Number of Parameters
    fNumPosParams = fCal_Par->GetNumParamsPosFit(); // Number of Parameters
    fCalParams = fCal_Par->GetAnodeCalParams();     // Array with the energy parameters
    fPosParams = fCal_Par->GetPosParams();          // Array with the position parameters

    R3BLOG(info, "Nb anodes: " << fNumAnodes);
    R3BLOG(info, "Nb parameters from pedestal fit: " << fNumParams);
    R3BLOG(info, "Nb parameters for position fit: " << fNumPosParams);

    // Count the number of dead anodes
    Int_t numdeadanodes = 0;
    for (Int_t i = 0; i < fNumAnodes; i++)
    {
        if (fCalParams->GetAt(fNumParams * i + 1) == -1)
        {
            numdeadanodes++;
        }
    }
    R3BLOG(info, "Nb of dead anodes in MUSIC: " << numdeadanodes);
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BMusicMapped2Cal::Init()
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
        R3BLOG(error, "musicCalPar container not found");
        return kFATAL;
    }

    fMusicMappedDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("MusicMappedData"));
    if (!fMusicMappedDataCA)
    {
        R3BLOG(error, "MusicMappedData not found");
        return kFATAL;
    }

    // OUTPUT DATA
    // Calibrated data
    fMusicCalDataCA = std::make_unique<TClonesArray>("R3BMusicCalData");
    rootManager->Register("MusicCalData", "MUSIC Cal", fMusicCalDataCA.get(), !fOnline);

    SetParameters();
    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMusicMapped2Cal::ReInit()
{
    SetParContainers();
    SetParameters();
    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BMusicMapped2Cal::Exec(Option_t* /*option*/)
{
    // Reset entries in the output array
    Reset();

    // Reading the Input -- Mapped Data --
    if (fMusicMappedDataCA->GetEntriesFast() == 0)
    {
        return;
    }
    const R3B::Music::MappedEvent event(*fMusicMappedDataCA, fNumAnodes);

    // Fill data only if there are trigger and TREF signals
    if (!event.HasReferences())
    {
        return;
    }

    for (Int_t i = 0; i < fNumAnodes; i++)
    {
        if (fCal_Par->GetInUse(i + 1) != 1)
        {
            continue;
        }

        const Double_t pedestal = fCalParams->GetAt(fNumParams * i);
        const Double_t slope = fCalParams->GetAt(fNumParams * i + 1);
        const Double_t a0 = fPosParams->GetAt(fNumPosParams * i);
        const Double_t a1 = fPosParams->GetAt(fNumPosParams * i + 1);
        for (const auto& hit : event.GetHits(i))
        {
            const auto energy = pedestal + slope * hit.energy;
            if (energy > 0.)
            {
                AddCalData(i + 1, a0 + a1 * (hit.time - event.GetTref()), energy);
            }
        }
    }
}

// -----   Public method Reset   ------------------------------------------------
void R3BMusicMapped2Cal::Reset()
{
    R3BLOG(debug1, "Clearing MusicCalData Structure");
    if (fMusicCalDataCA)
    {
        fMusicCalDataCA->Clear();
    }
}

// -----   Private method AddCalData  --------------------------------------------
R3BMusicCalData* R3BMusicMapped2Cal::AddCalData(UShort_t anodeid, Double_t dtime, Double_t energy)
{
    // It fills the R3BMusicCalData
    auto& clref = *fMusicCalDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BMusicCalData(anodeid, dtime, energy);
}

ClassImp(R3BMusicMapped2Cal)
