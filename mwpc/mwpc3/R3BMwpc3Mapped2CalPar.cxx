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
// -----         R3BMwpc3Mapped2CalPar source file            -----
// -----     Created 09/10/19 by J.L. Rodriguez-Sanchez       -----
// ----------------------------------------------------------------

#include "R3BMwpc3Mapped2CalPar.h"
#include "R3BLogger.h"
#include "R3BMwpc3CalPar.h"
#include "R3BMwpcMappedData.h"
#include "R3BMwpcPedestals.h"
#include "R3BShared.h"

#include <FairRootManager.h>
#include <FairRuntimeDb.h>

#include <TClonesArray.h>
#include <TH1F.h>

// R3BMwpc3Mapped2CalPar: Default Constructor --------------------------
R3BMwpc3Mapped2CalPar::R3BMwpc3Mapped2CalPar()
    : R3BMwpc3Mapped2CalPar("R3BMwpc3Mapped2CalPar", 1)
{
}

// R3BMwpc3Mapped2CalPar: Standard Constructor --------------------------
R3BMwpc3Mapped2CalPar::R3BMwpc3Mapped2CalPar(const char* name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BMwpc3Mapped2CalPar::Init()
{
    R3BLOG(info, "");

    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(error, "FairRootManager not found");
        return kFATAL;
    }

    fMwpcMappedDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("Mwpc3MappedData"));
    if (!fMwpcMappedDataCA)
    {
        R3BLOG(error, "Mwpc3MappedData not found");
        return kFATAL;
    }

    auto* rtdb = FairRuntimeDb::instance();
    if (!rtdb)
    {
        R3BLOG(error, "FairRuntimeDb not found");
        return kFATAL;
    }

    fPad_Par = dynamic_cast<R3BMwpc3CalPar*>(rtdb->getContainer("mwpc3CalPar"));
    if (!fPad_Par)
    {
        R3BLOG(error, "Couldn't get handle on mwpc3CalPar container");
        return kFATAL;
    }

    fh_Map_q_pad.clear();
    for (Int_t i = 0; i < fNumPadX + fNumPadY; i++)
    {
        const auto name = i < fNumPadX ? TString::Format("fh_Map_q_padx_%d", i + 1)
                                       : TString::Format("fh_Map_q_pady_%d", i + 1 - fNumPadX);
        fh_Map_q_pad.push_back(R3B::root_owned<TH1F>(name, name, fMapHistos_bins, fMapHistos_left, fMapHistos_right));
    }
    return kSUCCESS;
}

// -----   Public method ReInit   --------------------------------------------
InitStatus R3BMwpc3Mapped2CalPar::ReInit() { return kSUCCESS; }

// -----   Public method Exec   --------------------------------------------
void R3BMwpc3Mapped2CalPar::Exec(Option_t* /*option*/)
{
    const auto nHits = fMwpcMappedDataCA->GetEntriesFast();
    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* mappedData = dynamic_cast<const R3BMwpcMappedData*>(fMwpcMappedDataCA->At(i));
        if (!mappedData)
        {
            continue;
        }

        const auto plane = static_cast<Int_t>(mappedData->GetPlane());
        const auto pad = static_cast<Int_t>(mappedData->GetPad()) - 1; // 0-based
        const auto index = R3B::Mwpc::GetPadIndex(plane, pad, fNumPadX, false);
        if (index < 0 || index >= static_cast<Int_t>(fh_Map_q_pad.size()))
        {
            R3BLOG(error, "Plane " << plane << " and pad " << mappedData->GetPad() << " do not exist in MWPC3");
            continue;
        }
        fh_Map_q_pad[index]->Fill(mappedData->GetQ());
    }
}

// ---- Public method Finish   --------------------------------------------------
void R3BMwpc3Mapped2CalPar::FinishTask() { SearchPedestals(); }

//---- Search Pedestals   -------------------------------------------------------
void R3BMwpc3Mapped2CalPar::SearchPedestals()
{
    R3BLOG(info, "Search pedestals");
    R3B::Mwpc::SearchPedestals(*fPad_Par,
                               fh_Map_q_pad,
                               { fNumPadX, fNumPadY, fNumParams, fMapHistos_left, fMapHistos_right, fMinStadistics },
                               false);
}

ClassImp(R3BMwpc3Mapped2CalPar)
