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

// ------------------------------------------------------------
// -----        R3BMwpcCorrelationOnlineSpectra           -----
// -----    Created 02/12/19 by J.L. Rodriguez-Sanchez    -----
// -----           Fill MWPC online histograms            -----
// ------------------------------------------------------------

/*
 * This task should fill histograms with MWPC online data correlations
 */

#include "R3BMwpcCorrelationOnlineSpectra.h"
#include "R3BLogger.h"
#include "R3BMwpcCalData.h"
#include "R3BMwpcHitData.h"
#include "R3BMwpcOnlineUtils.h"
#include "R3BShared.h"

#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRunOnline.h>

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TFolder.h>
#include <TH2F.h>
#include <THttpServer.h>
#include <TRandom.h>

using namespace R3B::Mwpc;

namespace
{
    MaxPads FindMaxPads(const TClonesArray& items)
    {
        MaxPads maxPads;
        for (Int_t ihit = 0; ihit < items.GetEntriesFast(); ihit++)
        {
            if (const auto* hit = dynamic_cast<const R3BMwpcCalData*>(items.At(ihit)))
            {
                maxPads.Add(*hit);
            }
        }
        return maxPads;
    }

    // Last hit of the event
    const R3BMwpcHitData* GetLastHit(const TClonesArray& items)
    {
        const R3BMwpcHitData* lastHit = nullptr;
        for (Int_t ihit = 0; ihit < items.GetEntriesFast(); ihit++)
        {
            if (const auto* hit = dynamic_cast<const R3BMwpcHitData*>(items.At(ihit)))
            {
                lastHit = hit;
            }
        }
        return lastHit;
    }

    // The positions that could not be reconstructed are NaN or -1000 mm
    bool IsGoodHit(const R3BMwpcHitData* hit)
    {
        constexpr double MinPosition = -500.;
        return hit && hit->GetX() > MinPosition && hit->GetY() > MinPosition;
    }
} // namespace

R3BMwpcCorrelationOnlineSpectra::R3BMwpcCorrelationOnlineSpectra()
    : R3BMwpcCorrelationOnlineSpectra("MwpcCorrelationOnlineSpectra", 1, "Mwpc1", "Mwpc2")
{
}

R3BMwpcCorrelationOnlineSpectra::R3BMwpcCorrelationOnlineSpectra(const TString& name,
                                                                 Int_t iVerbose,
                                                                 const TString& namedet1,
                                                                 const TString& namedet2)
    : FairTask(name, iVerbose)
    , fNameDet1(namedet1)
    , fNameDet2(namedet2)
{
}

InitStatus R3BMwpcCorrelationOnlineSpectra::Init()
{
    R3BLOG(info, fNameDet1 << " vs " << fNameDet2);

    auto* mgr = FairRootManager::Instance();
    if (!mgr)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    auto* run = FairRunOnline::Instance();
    if (!run || !run->GetHttpServer())
    {
        R3BLOG(fatal, "FairRunOnline or its http server not found");
        return kFATAL;
    }
    run->GetHttpServer()->Register("", this);

    // get access to cal data of the mwpc detectors
    fCalItemsMwpc1 = dynamic_cast<TClonesArray*>(mgr->GetObject(fNameDet1 + "CalData"));
    R3BLOG_IF(fatal, !fCalItemsMwpc1, fNameDet1 + "CalData not found");

    fCalItemsMwpc2 = dynamic_cast<TClonesArray*>(mgr->GetObject(fNameDet2 + "CalData"));
    R3BLOG_IF(fatal, !fCalItemsMwpc2, fNameDet2 + "CalData not found");

    // get access to hit data of the mwpc detectors
    fHitItemsMwpc1 = dynamic_cast<TClonesArray*>(mgr->GetObject(fNameDet1 + "HitData"));
    R3BLOG_IF(warn, !fHitItemsMwpc1, fNameDet1 + "HitData not found");

    fHitItemsMwpc2 = dynamic_cast<TClonesArray*>(mgr->GetObject(fNameDet2 + "HitData"));
    R3BLOG_IF(warn, !fHitItemsMwpc2, fNameDet2 + "HitData not found");

    // Create histograms for detectors
    CreateHistos();

    // MAIN FOLDER
    const auto names = fNameDet1 + "-" + fNameDet2;
    auto* mainfolMW = new TFolder(names, names + " info"); // NOLINT, owned by FairRunOnline
    mainfolMW->Add(cMWPCCal2D);
    if (fHitItemsMwpc1 && fHitItemsMwpc2)
    {
        mainfolMW->Add(cMWPCHit2D);
    }
    run->AddObject(mainfolMW);

    // Register command to reset histograms
    run->GetHttpServer()->RegisterCommand("Reset_" + fNameDet1 + "_" + fNameDet2 + "_HIST",
                                          TString::Format("/Objects/%s/->Reset_Histo()", GetName()));

    return kSUCCESS;
}

void R3BMwpcCorrelationOnlineSpectra::CreateHistos()
{
    const bool isMwpc3 = fNameDet2 == "Mwpc3";
    const auto names = fNameDet1 + "_" + fNameDet2;
    const auto prefix = "fh2_" + names;
    const auto titleX = "Position-X: " + fNameDet1 + " vs " + fNameDet2;
    const auto titleY = "Position-Y: " + fNameDet1 + " vs " + fNameDet2;

    // MWPC: Cal data
    cMWPCCal2D = CreateCanvas(names + "_cal", fNameDet1 + "-" + fNameDet2 + " cal info", 2, 1);

    const int nbPadsX = isMwpc3 ? 288 : 64;
    fh2_mwpc_calx = R3B::root_owned<TH2F>(prefix + "_calx", titleX, 64, 0.5, 64.5, nbPadsX, 0.5, nbPadsX + 0.5);
    SetStyle(fh2_mwpc_calx, fNameDet1 + "-X [pads]", fNameDet2 + "-X [pads]");
    DrawHist(cMWPCCal2D, 1, fh2_mwpc_calx);

    const int nbPadsY = isMwpc3 ? 120 : 64;
    fh2_mwpc_caly = R3B::root_owned<TH2F>(prefix + "_caly", titleY, 64, 0.5, 64.5, nbPadsY, 0.5, nbPadsY + 0.5);
    SetStyle(fh2_mwpc_caly, fNameDet1 + "-Y [pads]", fNameDet2 + "-Y [pads]");
    DrawHist(cMWPCCal2D, 2, fh2_mwpc_caly);

    // MWPC: Hit data
    cMWPCHit2D = CreateCanvas(names + "_hit", fNameDet1 + "-" + fNameDet2 + " hit info", 2, 1);

    const auto nameHitX = "fh2_" + fNameDet1 + "-" + fNameDet2 + "_hitx";
    fh2_mwpc_hitx = isMwpc3 ? R3B::root_owned<TH2F>(nameHitX, titleX, 600, -100., 100., 1200, -450., 450.)
                            : R3B::root_owned<TH2F>(nameHitX, titleX, 500, -100., 100., 500, -100., 100.);
    SetStyle(fh2_mwpc_hitx, fNameDet1 + "-X [mm]", fNameDet2 + "-X [mm]");
    DrawHist(cMWPCHit2D, 1, fh2_mwpc_hitx);

    fh2_mwpc_hity = isMwpc3 ? R3B::root_owned<TH2F>(prefix + "_hity", titleY, 600, -100., 100., 800, -300., 300.)
                            : R3B::root_owned<TH2F>(prefix + "_hity", titleY, 500, -100., 100., 500, -100., 100.);
    SetStyle(fh2_mwpc_hity, fNameDet1 + "-Y [mm]", fNameDet2 + "-Y [mm]");
    DrawHist(cMWPCHit2D, 2, fh2_mwpc_hity);

    fHistos = { fh2_mwpc_calx, fh2_mwpc_caly, fh2_mwpc_hitx, fh2_mwpc_hity };
}

void R3BMwpcCorrelationOnlineSpectra::Reset_Histo()
{
    R3BLOG(info, fNameDet1 << " vs " << fNameDet2);
    for (auto* hist : fHistos)
    {
        hist->Reset();
    }
}

void R3BMwpcCorrelationOnlineSpectra::Exec(Option_t* /*option*/)
{
    // Fill Cal data
    if (HasData(fCalItemsMwpc1) && HasData(fCalItemsMwpc2))
    {
        const auto mw1 = FindMaxPads(*fCalItemsMwpc1);
        const auto mw2 = FindMaxPads(*fCalItemsMwpc2);
        if (mw1.GetX() > -1 && mw2.GetX() > -1)
        {
            fh2_mwpc_calx->Fill(mw1.GetX() + gRandom->Uniform(-0.5, 0.5), mw2.GetX() + gRandom->Uniform(-0.5, 0.5));
        }
        if (mw1.GetY() > -1 && mw2.GetY() > -1)
        {
            fh2_mwpc_caly->Fill(mw1.GetY() + gRandom->Uniform(-0.5, 0.5), mw2.GetY() + gRandom->Uniform(-0.5, 0.5));
        }
    }

    // Fill Hit data
    if (HasData(fHitItemsMwpc1) && HasData(fHitItemsMwpc2))
    {
        const auto* mw1 = GetLastHit(*fHitItemsMwpc1);
        const auto* mw2 = GetLastHit(*fHitItemsMwpc2);
        if (IsGoodHit(mw1) && IsGoodHit(mw2))
        {
            fh2_mwpc_hitx->Fill(mw1->GetX(), mw2->GetX());
            fh2_mwpc_hity->Fill(mw1->GetY(), mw2->GetY());
        }
    }

    fNEvents += 1;
}

void R3BMwpcCorrelationOnlineSpectra::FinishEvent()
{
    ClearData(fCalItemsMwpc1);
    ClearData(fHitItemsMwpc1);
    ClearData(fCalItemsMwpc2);
    ClearData(fHitItemsMwpc2);
}

void R3BMwpcCorrelationOnlineSpectra::FinishTask()
{
    if (fCalItemsMwpc1 && fCalItemsMwpc2)
    {
        cMWPCCal2D->Write();
    }
    if (fHitItemsMwpc1 && fHitItemsMwpc2)
    {
        cMWPCHit2D->Write();
    }
}

ClassImp(R3BMwpcCorrelationOnlineSpectra)
