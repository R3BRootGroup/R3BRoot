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

/*
 * This task should fill histograms with MWPC online data correlations
 */

#include "R3BMusliVsMwpcOnlineSpectra.h"
#include "R3BLogger.h"
#include "R3BMusliLayout.h"
#include "R3BMusliOnlineUtils.h"
#include "R3BMwpcHitData.h"
#include "R3BShared.h"
#include "R3BTGeoPar.h"

#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRunOnline.h>
#include <FairRuntimeDb.h>

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TFolder.h>
#include <TH2D.h>
#include <THttpServer.h>

using namespace R3B::Musli;

R3BMusliVsMwpcOnlineSpectra::R3BMusliVsMwpcOnlineSpectra()
    : R3BMusliVsMwpcOnlineSpectra("MusicVsMwpcOnlineSpectra", 1, "Mwpc1", "Mwpc0")
{
}

R3BMusliVsMwpcOnlineSpectra::R3BMusliVsMwpcOnlineSpectra(const TString& name,
                                                         Int_t iVerbose,
                                                         const TString& namedet1,
                                                         const TString& namedet2)
    : FairTask(name, iVerbose)
{
    fMwpcs[0].name = namedet1;
    fMwpcs[1].name = namedet2;
}

void R3BMusliVsMwpcOnlineSpectra::SetParContainers()
{
    // Parameter Container
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    for (auto& mwpc : fMwpcs)
    {
        mwpc.geo = dynamic_cast<R3BTGeoPar*>(rtdb->getContainer(mwpc.name + "GeoPar"));
        R3BLOG_IF(error, !mwpc.geo, "Could not access to " << mwpc.name << "GeoPar container");
    }
}

InitStatus R3BMusliVsMwpcOnlineSpectra::Init()
{
    R3BLOG(info, fMwpcs[0].name << " and " << fMwpcs[1].name);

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

    // get access to mapped data of the musli detectors
    fMapMusli = dynamic_cast<TClonesArray*>(mgr->GetObject("MusliMappedData"));
    if (!fMapMusli)
    {
        R3BLOG(error, "MusliMappedData not found");
        return kFATAL;
    }

    // get access to cal data of the musli detectors
    fCalMusli = dynamic_cast<TClonesArray*>(mgr->GetObject("MusliCalData"));
    R3BLOG_IF(info, !fCalMusli, "No MusliCalData found");

    // get access to hit data of the musli detectors
    fHitMusli = dynamic_cast<TClonesArray*>(mgr->GetObject("MusliHitData"));
    R3BLOG_IF(info, !fHitMusli, "No MusliHitData found");

    // get access to hit data of mwpcs
    for (auto& mwpc : fMwpcs)
    {
        mwpc.hits = dynamic_cast<TClonesArray*>(mgr->GetObject(mwpc.name + "HitData"));
        R3BLOG_IF(warn, !mwpc.hits, mwpc.name << "HitData not found");
    }

    // Create histograms for detectors
    CreateHistos();

    // MAIN FOLDER-MusliVsMwpc
    auto* mainfolMusliVsMw = new TFolder("MusliVsMw", "Music Light Ion vs Mwpc info"); // NOLINT, owned by FairRunOnline
    for (const auto* canvases : { &fMapCanvas, &fCalCanvas, &fHitCanvas })
    {
        for (auto* canvas : *canvases)
        {
            mainfolMusliVsMw->Add(canvas);
        }
    }
    run->AddObject(mainfolMusliVsMw);

    // Register command to reset histograms
    run->GetHttpServer()->RegisterCommand("Reset_MUSLIvsMWPC_HIST",
                                          TString::Format("/Objects/%s/->Reset_Histo()", GetName()));

    return kSUCCESS;
}

void R3BMusliVsMwpcOnlineSpectra::AddHist(TCanvas* canvas, Int_t pad, TH1* hist, const char* xTitle, const char* yTitle)
{
    DrawHist(canvas, pad, hist, xTitle, yTitle);
    fHistos.push_back(hist);
}

void R3BMusliVsMwpcOnlineSpectra::CreateHistos()
{
    // The names of the canvases and histograms end in X1 for the first Mwpc and X2 for the second one
    const std::array<const char*, 2> xNames{ "X1", "X2" };
    const std::array<TString, 2> xTitles{ "X position in the first Mwpc [mm] (" + fMwpcs[0].name + ")",
                                          "X position in the second Mwpc [mm] (" + fMwpcs[1].name + ")" };

    // === MAPPED-MUSLI vs HIT-MWPC and CAL-MUSLI vs HIT-MWPC === //
    for (size_t det = 0; det < fMwpcs.size(); det++)
    {
        auto& mwpc = fMwpcs[det];
        const TString xName = xNames[det];

        auto* cMap = CreateCanvas("mapMusVsMw_DTvs" + xName, 5, 3);
        auto* cCal = CreateCanvas("calMusVsMw_DTvs" + xName, 5, 3);
        fMapCanvas.push_back(cMap);
        fCalCanvas.push_back(cCal);

        for (const auto& type : AnodeTypes)
        {
            for (int j = 0; j < type.nbGroups; j++)
            {
                const auto pad = type.first + j + 1;
                mwpc.fh2_mapDTvsX.push_back(
                    R3B::root_owned<TH2D>("fh2_MusMapDT_vs_" + xName + "_" + NameOfAnodes(type, j),
                                          "DTmap " + TitleOfAnodes(type, j) + " vs " + xName,
                                          1000,
                                          -100,
                                          100,
                                          1000,
                                          10000,
                                          30000));
                AddHist(cMap, pad, mwpc.fh2_mapDTvsX.back(), xTitles[det], "Raw Drift Time [100ps]");

                mwpc.fh2_calDTvsX.push_back(
                    R3B::root_owned<TH2D>("fh2_MusCalDT_vs_" + xName + "_" + NameOfAnodes(type, j),
                                          "DTcal " + TitleOfAnodes(type, j) + " vs " + xName,
                                          1000,
                                          -100,
                                          100,
                                          1000,
                                          -100,
                                          100));
                AddHist(cCal, pad, mwpc.fh2_calDTvsX.back(), xTitles[det], "Calibrated Drift Time [mm]");
            }
        }
    }

    // === HIT-MUSLI vs HIT-MWPC === //

    // One canvas for each Mwpc with one histogram for each type of anodes
    const auto createHitHistos = [&](auto Mwpc::* hists,
                                     const char* data,
                                     const char* title,
                                     const char* yTitle,
                                     int bins,
                                     double min,
                                     double max)
    {
        for (size_t det = 0; det < fMwpcs.size(); det++)
        {
            auto* canvas = CreateCanvas(TString::Format("hitMusVsMw_%svs%s", data, xNames[det]), 2, 2);
            fHitCanvas.push_back(canvas);
            for (int i = 0; i < NbTypes; i++)
            {
                const auto nbAnodes = AnodeTypes[i].nbAnodes;
                auto* hist = R3B::root_owned<TH2D>(
                    TString::Format("fh2_MusHit%s%d_vs_%s", data, nbAnodes, xNames[det]),
                    TString::Format("%s for data with nb anodes %02d vs %s", title, nbAnodes, xNames[det]),
                    1000,
                    -100,
                    100,
                    bins,
                    min,
                    max);
                AddHist(canvas, i + 1, hist, xTitles[det], yTitle);
                (fMwpcs[det].*hists).push_back(hist);
            }
        }
    };
    createHitHistos(&Mwpc::fh2_hitEvsX, "E", "Average E", "Average Energy [channels]", 1600, 0, 64000);
    createHitHistos(&Mwpc::fh2_hitZvsX, "Z", "Z charge", "Atomic charge (Z)", 800, 2, 10);
    createHitHistos(
        &Mwpc::fh2_hitXvsX, "X", "X middle of MusLI", "Rough position in the middle of MusLI [mm]", 1000, -100, 100);

    for (size_t det = 0; det < fMwpcs.size(); det++)
    {
        const TString xName = xNames[det];
        auto* canvas = CreateCanvas("hitMusVsMw_THETAvs" + xName);
        fHitCanvas.push_back(canvas);

        auto& hist = fMwpcs[det].fh2_hitTvsX;
        hist = R3B::root_owned<TH2D>(
            "fh2_MusHitTheta_vs_" + xName, "Theta from MusLI vs " + xName, 1000, -100, 100, 1000, -0.1, 0.1);
        AddHist(canvas, 0, hist, xTitles[det], "Theta from MusLI [rad]");
    }
}

void R3BMusliVsMwpcOnlineSpectra::Reset_Histo()
{
    R3BLOG(info, "");
    for (auto* hist : fHistos)
    {
        hist->Reset();
    }
}

Double_t R3BMusliVsMwpcOnlineSpectra::GetPosX(const Mwpc& mwpc)
{
    constexpr Double_t DefaultPosX = -100.;
    if (!mwpc.hits || !mwpc.geo || mwpc.hits->GetEntriesFast() != 1)
    {
        return DefaultPosX;
    }
    const auto* hit = dynamic_cast<const R3BMwpcHitData*>(mwpc.hits->At(0));
    return hit ? hit->GetX() + mwpc.geo->GetPosX() : DefaultPosX;
}

void R3BMusliVsMwpcOnlineSpectra::Exec(Option_t* /*option*/)
{
    const std::array<Double_t, 2> posX{ GetPosX(fMwpcs[0]), GetPosX(fMwpcs[1]) };

    // --- MAPPED MUSLI DATA --- //
    if (HasData(fMapMusli))
    {
        const auto signals = ReadMappedData(*fMapMusli);
        const UInt_t tref = (signals[Tref].mult == 1) ? signals[Tref].time : 0;
        for (int i = 0; i < NbGroups; i++)
        {
            if (signals[i].mult == 1 && tref > 0)
            {
                fMwpcs[0].fh2_mapDTvsX[i]->Fill(posX[0], signals[i].time - tref);
                fMwpcs[1].fh2_mapDTvsX[i]->Fill(posX[1], signals[i].time - tref);
            }
        }
    }

    // --- CAL MUSLI DATA --- //
    if (HasData(fCalMusli))
    {
        const auto signals = ReadCalData(*fCalMusli);
        for (int i = 0; i < NbGroups; i++)
        {
            if (signals[i].mult == 1)
            {
                fMwpcs[0].fh2_calDTvsX[i]->Fill(posX[0], signals[i].dt);
                fMwpcs[1].fh2_calDTvsX[i]->Fill(posX[1], signals[i].dt);
            }
        }
    }

    // --- HIT MUSLI DATA --- //
    if (HasData(fHitMusli))
    {
        const auto types = ReadHitData(*fHitMusli);
        for (int i = 0; i < NbTypes; i++)
        {
            const auto& hit = types[i];
            if (hit.mult != 1)
            {
                continue;
            }
            for (size_t det = 0; det < fMwpcs.size(); det++)
            {
                const auto& mwpc = fMwpcs[det];
                mwpc.fh2_hitEvsX[i]->Fill(posX[det], hit.energy);
                mwpc.fh2_hitZvsX[i]->Fill(posX[det], hit.charge);
                mwpc.fh2_hitXvsX[i]->Fill(posX[det], hit.xpos);
                if (i == 0) // theta is only available for the groups of 2 anodes
                {
                    mwpc.fh2_hitTvsX->Fill(posX[det], hit.theta);
                }
            }
        }
    }

    fNEvents += 1;
}

void R3BMusliVsMwpcOnlineSpectra::FinishEvent()
{
    for (auto* items : { fMapMusli, fCalMusli, fHitMusli, fMwpcs[0].hits, fMwpcs[1].hits })
    {
        if (items)
        {
            items->Clear();
        }
    }
}

void R3BMusliVsMwpcOnlineSpectra::FinishTask()
{
    if (!fMwpcs[0].hits || !fMwpcs[1].hits)
    {
        return;
    }

    const auto write = [](const TClonesArray* items, const std::vector<TCanvas*>& canvases)
    {
        if (!items)
        {
            return;
        }
        for (auto* canvas : canvases)
        {
            canvas->Write();
        }
    };
    write(fMapMusli, fMapCanvas);
    write(fCalMusli, fCalCanvas);
    write(fHitMusli, fHitCanvas);
}

ClassImp(R3BMusliVsMwpcOnlineSpectra)
