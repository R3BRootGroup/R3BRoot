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

// ---------------------------------------------------------------------
// -----         R3BMusicMapped2CalPar_S515 source file            -----
// -----           Created 23/03/22 by M. Feijoo Fontán            -----
// ---------------------------------------------------------------------

// R3B headers
#include "R3BMusicMapped2CalPar_S515.h"
#include "R3BLogger.h"
#include "R3BLosHitData.h"
#include "R3BMusicCalPar.h"
#include "R3BMusicMappedEvent.h"
#include "R3BMusicPositionFit.h"
#include "R3BMwpcHitData.h"

// Fair headers
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// ROOT headers
#include <TClonesArray.h>

// R3BMusicMapped2CalPar_S515: Default Constructor --------------------------
R3BMusicMapped2CalPar_S515::R3BMusicMapped2CalPar_S515()
    : R3BMusicMapped2CalPar_S515("R3B Music Angle Calibrator", 1)
{
}

// R3BMusicMapped2CalPar_S515: Standard Constructor --------------------------
R3BMusicMapped2CalPar_S515::R3BMusicMapped2CalPar_S515(const TString& name,
                                                       Int_t iVerbose,
                                                       const TString& namedeta,
                                                       const TString& namedetb)
    : FairTask(name, iVerbose)
    , fNameDetA(namedeta)
    , fNameDetB(namedetb)
{
}

// Virtual R3BMusicMapped2CalPar_S515: Destructor
R3BMusicMapped2CalPar_S515::~R3BMusicMapped2CalPar_S515() = default;

// -----   Public method Init   --------------------------------------------
InitStatus R3BMusicMapped2CalPar_S515::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(error, "FairRootManager not found");
        return kFATAL;
    }

    const auto getArray = [rootManager](const TString& name)
    {
        auto* array = dynamic_cast<TClonesArray*>(rootManager->GetObject(name));
        R3BLOG_IF(error, !array, name << " not found");
        return array;
    };

    fMusicMappedDataCA = getArray("MusicMappedData");

    // get access to hit data of the mwpc and los
    fHitItemsMwpcA = getArray(fNameDetA + "HitData");
    fHitItemsLos = getArray(fNameDetB + "Hit");
    if (!fMusicMappedDataCA || !fHitItemsMwpcA || !fHitItemsLos)
    {
        return kFATAL;
    }

    auto* rtdb = FairRuntimeDb::instance();
    if (!rtdb)
    {
        R3BLOG(error, "FairRuntimeDb not found");
        return kFATAL;
    }

    fCal_Par = dynamic_cast<R3BMusicCalPar*>(rtdb->getContainer("musicCalPar"));
    if (!fCal_Par)
    {
        R3BLOG(error, "Couldn't get handle on musicCalPar container");
        return kFATAL;
    }

    // Define TGraph for fits
    fg_anode = R3B::Music::CreatePositionGraphs(fNumAnodes);

    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMusicMapped2CalPar_S515::ReInit() { return kSUCCESS; }

// -----   Public method Execution   --------------------------------------------
void R3BMusicMapped2CalPar_S515::Exec(Option_t* /*option*/)
{
    using namespace R3B::Music;

    // Only events with one hit in each detector
    if (fMusicMappedDataCA->GetEntriesFast() < 3 || fHitItemsMwpcA->GetEntriesFast() != 1 ||
        fHitItemsLos->GetEntriesFast() != 1)
    {
        return;
    }

    const auto* hitA = dynamic_cast<const R3BMwpcHitData*>(fHitItemsMwpcA->At(0));
    const auto* hitB = dynamic_cast<const R3BLosHitData*>(fHitItemsLos->At(0));
    if (!hitA || !hitB)
    {
        return;
    }

    // Reading the Input -- Mapped Data --
    // Fill data only if there are trigger and TREF signals
    const MappedEvent event(*fMusicMappedDataCA, fNumAnodes);
    if (!event.HasReferences())
    {
        return;
    }

    // Mwpc hits are in mm and Los hits in cm
    const Track track(hitA->GetX(), hitB->GetX_cm() * 10., fPosMwpcA, fPosLos);
    FillPositionGraphs(fg_anode, event, track, fPosMusic, [](Double_t time) { return time; });
}

void R3BMusicMapped2CalPar_S515::FinishTask()
{
    R3B::Music::FitPositionGraphs(
        *fCal_Par, fg_anode, { fNumParams, fNumPosParams, fMinStadistics, fLimit_left, fLimit_right });
}

ClassImp(R3BMusicMapped2CalPar_S515)
