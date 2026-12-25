/******************************************************************************
 *   Copyright (C) 2020 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2020-2026 Members of R3B Collaboration                     *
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
// -----           R3BMusicMapped2CalPar source file               -----
// -----      Created 29/01/20 by J.L. Rodriguez-Sanchez           -----
// ---------------------------------------------------------------------

// R3B headers
#include "R3BMusicMapped2CalPar.h"
#include "R3BCoarseTimeStitch.h"
#include "R3BLogger.h"
#include "R3BMusicCalPar.h"
#include "R3BMusicMappedEvent.h"
#include "R3BMusicPositionFit.h"
#include "R3BMwpcHitData.h"

// Fair headers
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// ROOT headers
#include <TClonesArray.h>

// R3BMusicMapped2CalPar: Default Constructor --------------------------
R3BMusicMapped2CalPar::R3BMusicMapped2CalPar()
    : R3BMusicMapped2CalPar("R3BMusicMapped2CalPar", 1)
{
}

// R3BMusicMapped2CalPar: Standard Constructor --------------------------
R3BMusicMapped2CalPar::R3BMusicMapped2CalPar(const TString& name,
                                             Int_t iVerbose,
                                             const TString& namedeta,
                                             const TString& namedetb)
    : FairTask(name, iVerbose)
    , fNameDetA(namedeta)
    , fNameDetB(namedetb)
{
}

// Virtual R3BMusicMapped2CalPar: Destructor
R3BMusicMapped2CalPar::~R3BMusicMapped2CalPar() = default;

// -----   Public method Init   --------------------------------------------
InitStatus R3BMusicMapped2CalPar::Init()
{
    R3BLOG(info, "");

    // The hits of Los are not Mwpc hits
    if (fNameDetA == "Los")
    {
        R3BLOG(error, "Los cannot be used here, use the task R3BMusicMapped2CalPar_S515 instead");
        return kFATAL;
    }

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

    // get access to hit data of detA and detB
    fHitItemsDetA = getArray(fNameDetA + "HitData");
    fHitItemsDetB = getArray(fNameDetB + "HitData");
    if (!fMusicMappedDataCA || !fHitItemsDetA || !fHitItemsDetB)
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
InitStatus R3BMusicMapped2CalPar::ReInit() { return kSUCCESS; }

// -----   Public method Execution   --------------------------------------------
void R3BMusicMapped2CalPar::Exec(Option_t* /*option*/)
{
    using namespace R3B::Music;

    // Only events with one hit in each detector
    if (fMusicMappedDataCA->GetEntriesFast() < 3 || fHitItemsDetA->GetEntriesFast() != 1 ||
        fHitItemsDetB->GetEntriesFast() != 1)
    {
        return;
    }

    const auto* hitA = dynamic_cast<const R3BMwpcHitData*>(fHitItemsDetA->At(0));
    const auto* hitB = dynamic_cast<const R3BMwpcHitData*>(fHitItemsDetB->At(0));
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

    const Track track(hitA->GetX(), hitB->GetX(), fPosDetA, fPosDetB);
    R3BCoarseTimeStitch timeStitch; // to correlate VFTX times
    FillPositionGraphs(fg_anode,
                       event,
                       track,
                       fPosMusic,
                       [&timeStitch](Double_t time) { return timeStitch.GetTime(time, "vftx", "vftx"); });
}

void R3BMusicMapped2CalPar::FinishTask()
{
    R3B::Music::FitPositionGraphs(
        *fCal_Par, fg_anode, { fNumParams, fNumPosParams, fMinStadistics, fLimit_left, fLimit_right });
}

ClassImp(R3BMusicMapped2CalPar)
