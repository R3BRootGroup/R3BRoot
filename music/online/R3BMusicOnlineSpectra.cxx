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
// -----                  R3BMusicOnlineSpectra           -----
// -----    Created 29/09/19  by J.L. Rodriguez-Sanchez   -----
// -----           Fill MUSIC online histograms           -----
// ------------------------------------------------------------

/*
 * This task should fill histograms with MUSIC online data
 */

#include "R3BMusicOnlineSpectra.h"
#include "R3BEventHeader.h"
#include "R3BLogger.h"
#include "R3BMusicCalData.h"
#include "R3BMusicHitData.h"
#include "R3BMusicLayout.h"
#include "R3BMusicMappedData.h"
#include "R3BShared.h"

#include <FairRootManager.h>
#include <FairRunOnline.h>

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TFolder.h>
#include <TH1F.h>
#include <TH2F.h>
#include <THttpServer.h>

using namespace R3B::Music;

namespace
{
    // The canvas is divided in nx * ny pads, or not divided by default
    TCanvas* CreateCanvas(const char* name, const char* title, int nx = 0, int ny = 0)
    {
        auto* canvas = new TCanvas(name, title, 10, 10, 800, 700); // NOLINT, owned by ROOT
        if (nx > 0 && ny > 0)
        {
            canvas->Divide(nx, ny);
        }
        return canvas;
    }

    bool HasData(const TClonesArray* items) { return items && items->GetEntriesFast() > 0; }

    // Data of one signal in the event, only the first hit
    struct Signal
    {
        Int_t mult = 0;
        Double_t energy = 0.;
        Double_t time = 0.;
    };

    // Mean energy of several anodes
    struct MeanEnergy
    {
        Double_t sum = 0.;
        Double_t nbHits = 0.;

        void Add(Double_t energy)
        {
            sum += energy;
            nbHits++;
        }
        [[nodiscard]] Double_t Get() const { return sum / nbHits; }
    };
} // namespace

R3BMusicOnlineSpectra::R3BMusicOnlineSpectra()
    : R3BMusicOnlineSpectra("MusicOnlineSpectra", 1)
{
}

R3BMusicOnlineSpectra::R3BMusicOnlineSpectra(const TString& name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

InitStatus R3BMusicOnlineSpectra::Init()
{
    R3BLOG(info, "");

    auto* mgr = FairRootManager::Instance();
    if (!mgr)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    // try to get a handle on the EventHeader. EventHeader may not be
    // present though and hence may be null. Take care when using.
    fHeader = dynamic_cast<R3BEventHeader*>(mgr->GetObject("EventHeader."));
    if (!fHeader)
    {
        fHeader = dynamic_cast<R3BEventHeader*>(mgr->GetObject("R3BEventHeader"));
    }
    R3BLOG_IF(warn, !fHeader && fExpId == 0, "EventHeader. not found, the default ranges will be used");

    auto* run = FairRunOnline::Instance();
    if (!run || !run->GetHttpServer())
    {
        R3BLOG(fatal, "FairRunOnline or its http server not found");
        return kFATAL;
    }
    run->GetHttpServer()->Register("", this);

    // get access to mapped data of the MUSIC
    fMappedItemsMus = dynamic_cast<TClonesArray*>(mgr->GetObject("MusicMappedData"));
    if (!fMappedItemsMus)
    {
        R3BLOG(error, "MusicMappedData not found");
        return kFATAL;
    }

    // get access to cal data of the MUSIC
    fCalItemsMus = dynamic_cast<TClonesArray*>(mgr->GetObject("MusicCalData"));
    R3BLOG_IF(warn, !fCalItemsMus, "MusicCalData not found");

    // get access to hit data of the MUSIC
    fHitItemsMus = dynamic_cast<TClonesArray*>(mgr->GetObject("MusicHitData"));
    R3BLOG_IF(warn, !fHitItemsMus, "MusicHitData not found");

    // This changes the energy range for some experiments
    // If fExpId is not set, global ExpId will be used
    const auto expId = (fExpId == 0 && fHeader) ? static_cast<Int_t>(fHeader->GetExpId()) : fExpId;
    if (expId == 515)
    {
        fERange = 64000;
        fZRange = 60;
    }

    // Create histograms for detectors
    CreateMappedHistos();
    CreateCalHistos();
    CreateHitHistos();

    // MAIN FOLDER-Music
    auto* mainfolMus = new TFolder("MUSIC", "MUSIC info"); // NOLINT, owned by FairRunOnline
    std::vector<TCanvas*> canvases{ cMusMap_E,          cMusMap_DT,     cMus_Mult,     cMus_Multhit,
                                    cMus_TRef_TTrigger, cMusMap_ESum,   cMusMap_ESum1, cMusMap_ESum2,
                                    cMusMap_EvsDT,      cMusMap_DTvsDT, cMus_EsumvsDT, cMusMap_ESum_vs_diffDT };
    if (fCalItemsMus)
    {
        canvases.push_back(cMusCal_Pos);
    }
    if (fHitItemsMus)
    {
        canvases.insert(canvases.end(), { cMus_Z, cMus_theta, cMus_zvstheta });
    }
    for (auto* canvas : canvases)
    {
        mainfolMus->Add(canvas);
    }
    run->AddObject(mainfolMus);

    // Register command to reset histograms
    run->GetHttpServer()->RegisterCommand("Reset_MUSIC_HIST",
                                          TString::Format("/Objects/%s/->Reset_Histo()", GetName()));

    return kSUCCESS;
}

void R3BMusicOnlineSpectra::AddHist(TCanvas* canvas, Int_t pad, TH1* hist, const char* xTitle, const char* yTitle)
{
    hist->GetXaxis()->SetTitle(xTitle);
    hist->GetYaxis()->SetTitle(yTitle);
    hist->GetYaxis()->SetTitleOffset(1.1);
    for (auto* axis : { hist->GetXaxis(), hist->GetYaxis() })
    {
        axis->CenterTitle(true);
        axis->SetLabelSize(0.045);
        axis->SetTitleSize(0.045);
    }
    canvas->cd(pad);
    hist->Draw(hist->GetDimension() == 2 ? "col" : "");
    fHistos.push_back(hist);
}

// -----   Histograms at MAPPED level   -----------------------------------------
void R3BMusicOnlineSpectra::CreateMappedHistos()
{
    // MUSIC: Map data
    cMusMap_E = CreateCanvas("Mus_Emap", "", 2, 4);
    for (Int_t j = 0; j < NbAnodes; j++)
    {
        fh1_Musmap_E.push_back(R3B::root_owned<TH1F>(
            TString::Format("fh1_Mus_Emap_a%d", j + 1), TString::Format("Anode %d", j + 1), fERange, 0, fERange));
        fh1_Musmap_E[j]->SetFillColor(31);
        AddHist(cMusMap_E, j + 1, fh1_Musmap_E[j], "Energy [channels]", "Counts");
    }

    // Energy vs Drift-times
    cMusMap_EvsDT = CreateCanvas("Mus_EvsDT", "", 2, 4);
    for (Int_t j = 0; j < NbAnodes; j++)
    {
        fh2_Mus_EneRawVsDriftTime.push_back(R3B::root_owned<TH2F>(TString::Format("fh1_Mus_EvsDT_a%d", j + 1),
                                                                  TString::Format("Anode %d", j + 1),
                                                                  fERange / 50,
                                                                  0,
                                                                  fERange,
                                                                  1000,
                                                                  -30000,
                                                                  30000));
        AddHist(cMusMap_EvsDT, j + 1, fh2_Mus_EneRawVsDriftTime[j], "Energy [channels]", "Drift time [channels]");
    }

    cMus_EsumvsDT = CreateCanvas("Mus_EsumvsDT6", "Music: Esum vs DT-anode 6");
    fh2_Mus_ESum_vs_DT = R3B::root_owned<TH2F>(
        "fh2_Mus_EsumVsDT6", "Esum versus Drift Time anode 6", 3000, 5000, 25000, fERange / 50, 0, fERange);
    AddHist(cMus_EsumvsDT, 0, fh2_Mus_ESum_vs_DT, "Drift time [channels]", "Energy [channels]");

    // Drift-times
    cMusMap_DT = CreateCanvas("Mus_DTmap", "", 2, 4);
    for (Int_t j = 0; j < NbAnodes; j++)
    {
        fh1_Musmap_DT.push_back(R3B::root_owned<TH1F>(
            TString::Format("fh1_Mus_DTmap_a%d", j + 1), TString::Format("Anode %d", j + 1), 6000, -30000, 30000));
        fh1_Musmap_DT[j]->SetFillColor(31);
        AddHist(cMusMap_DT, j + 1, fh1_Musmap_DT[j], "Drift time [channels]", "Counts");
    }

    // Comparison of drift-times
    cMusMap_DTvsDT = CreateCanvas("Mus_DTvsDT", "Mus_DTvsDT", 2, 4);
    for (Int_t j = 0; j < NbAnodes - 1; j++)
    {
        fh2_Mus_DTvsDT.push_back(R3B::root_owned<TH2F>(TString::Format("fh2_Mus_DTvsDT_a%dvs%d", j + 1, j + 2),
                                                       TString::Format("Anode-%d vs Anode-%d", j + 1, j + 2),
                                                       1000,
                                                       0,
                                                       30000,
                                                       1000,
                                                       0,
                                                       30000));
        AddHist(cMusMap_DTvsDT,
                j + 1,
                fh2_Mus_DTvsDT[j],
                TString::Format("Drift time %d [channels]", j + 1),
                TString::Format("Drift time %d [channels]", j + 2));
    }

    // Sum of energies in the anodes
    cMusMap_ESum = CreateCanvas("Mus_ESum_1,2", "Mus_ESum_1,2", 1, 2);
    fh1_Mus_ESum[0] = R3B::root_owned<TH1F>("fh1_Mus_ESum1", "Music:ESum:first", fERange, 0, fERange);
    fh1_Mus_ESum[0]->SetFillColor(31);
    AddHist(cMusMap_ESum, 1, fh1_Mus_ESum[0], "Energy [channels]", "Counts");

    fh1_Mus_ESum[1] = R3B::root_owned<TH1F>("fh1_Mus_ESum2", "Music:ESum:Second", fERange, 0, fERange);
    fh1_Mus_ESum[1]->SetFillColor(31);
    AddHist(cMusMap_ESum, 2, fh1_Mus_ESum[1], "Energy [channels]", "Counts");

    cMusMap_ESum1 = CreateCanvas("Mus_ESum", "Mus_ESum");
    fh1_Mus_ESum[2] = R3B::root_owned<TH1F>("fh1_tMus_ESum", "Music: ESum", fERange, 0, fERange);
    fh1_Mus_ESum[2]->SetFillColor(32);
    AddHist(cMusMap_ESum1, 0, fh1_Mus_ESum[2], "Energy [channels]", "Counts");

    cMusMap_ESum2 = CreateCanvas("Mus_E1vsE2", "Mus_E1vsE2");
    fh2_Mus_ESum = R3B::root_owned<TH2F>(
        "fh2_Mus_ESum", "Music: ESum1 vs Esum2", fERange / 50, 0, fERange, fERange / 50, 0, fERange);
    AddHist(cMusMap_ESum2, 0, fh2_Mus_ESum, "Energy1 [channels]", "Energy2 [channels]");

    // Multiplicities
    cMus_Mult = CreateCanvas("Mus_multiplicity", "Music: Multiplicity per anode");
    fh1_Musmap_mult =
        R3B::root_owned<TH1F>("fh1_Mus_mult", "Music: Multiplicity per anode", NbSignals, 0.5, NbSignals + 0.5);
    fh1_Musmap_mult->SetFillColor(31);
    AddHist(cMus_Mult, 0, fh1_Musmap_mult, "Anode", "Counts");

    cMus_Multhit = CreateCanvas("Mus_hit_multiplicity", "Music: Hit-multiplicity per anode");
    fh2_Musmap_multhit = R3B::root_owned<TH2F>(
        "fh2_Mus_multhit", "Music: Hit-Multiplicity per anode", NbSignals, 0.5, NbSignals + 0.5, 10, 0, 10);
    AddHist(cMus_Multhit, 0, fh2_Musmap_multhit, "Anode", "Number of hits");

    cMus_TRef_TTrigger = CreateCanvas("Mus_DRefTrigger", "MUSIC: TRef-TTrigger");
    fh1_Mus_treftrigger = R3B::root_owned<TH1F>("fh1_Mus_tref-ttrigger", "Music: TRef-TTrigger", 1000, -30000, 30000);
    AddHist(cMus_TRef_TTrigger, 0, fh1_Mus_treftrigger, "Anode", "Counts");

    // Esum vs difference DT7 - DT1
    cMusMap_ESum_vs_diffDT = CreateCanvas("Mus_ESum_vs_diffDT", "MUSIC: ESum vs. diff-DT (7-1)");
    fh2_Mus_ESum_vs_diffDT = R3B::root_owned<TH2F>(
        "fh2_Mus_ESum_vs_diff_DT", "Music:ESum vs: diff-DT", 2000, -2000, 2000, fERange / 20, 0, fERange);
    AddHist(cMusMap_ESum_vs_diffDT, 0, fh2_Mus_ESum_vs_diffDT, "Difference DT (7-1)", "Energy Sum [channels]");
}

// -----   Histograms at CAL level   --------------------------------------------
void R3BMusicOnlineSpectra::CreateCalHistos()
{
    // Cal data, position in mm for each anode
    cMusCal_Pos = CreateCanvas("Mus_Pos-X", "Pos-X in mm", 2, 4);
    for (Int_t j = 0; j < NbAnodes; j++)
    {
        fh1_Muscal_Pos.push_back(R3B::root_owned<TH1F>(
            TString::Format("fh1_Mus_Pos_a%d", j + 1), TString::Format("Anode %d", j + 1), 800, -100., 100.));
        fh1_Muscal_Pos[j]->SetFillColor(31);
        fh1_Muscal_Pos[j]->SetLineColor(1);
        AddHist(cMusCal_Pos, j + 1, fh1_Muscal_Pos[j], "Position-X [mm]", "Counts");
    }
}

// -----   Histograms at HIT level   --------------------------------------------
void R3BMusicOnlineSpectra::CreateHitHistos()
{
    cMus_Z = CreateCanvas("Mus_charge_z", "Mus: Charge Z");
    fh1_Mushit_z = R3B::root_owned<TH1F>("fh1_Mus_charge_z", "Music: Charge Z", fZRange * 40, 0, fZRange);
    fh1_Mushit_z->SetFillColor(28);
    fh1_Mushit_z->SetLineColor(1);
    AddHist(cMus_Z, 0, fh1_Mushit_z, "Charge (Z)", "Counts");

    cMus_theta = CreateCanvas("Mus_theta", "Mus: #theta_{XZ}");
    fh1_Mushit_theta = R3B::root_owned<TH1F>("fh1_Mus_theta", "Music: #theta_{XZ}", 900, -40, 40);
    fh1_Mushit_theta->SetFillColor(28);
    fh1_Mushit_theta->SetLineColor(1);
    AddHist(cMus_theta, 0, fh1_Mushit_theta, "#theta_{XZ} [mrad]", "Counts");

    cMus_zvstheta = CreateCanvas("Mus_charge_vs_theta", "Mus: Charge Z vs #theta_{XZ}");
    fh2_Mushit_zvstheta = R3B::root_owned<TH2F>(
        "fh2_Mus_Charge_Z_vs_theta", "Music: Charge Z vs #theta_{XZ}", 900, -40, 40, fZRange * 40, 0, fZRange);
    AddHist(cMus_zvstheta, 0, fh2_Mushit_zvstheta, "#theta_{XZ} [mrad]", "Charge (Z)");
}

void R3BMusicOnlineSpectra::Reset_Histo()
{
    R3BLOG(info, "");
    for (auto* hist : fHistos)
    {
        hist->Reset();
    }
}

void R3BMusicOnlineSpectra::Exec(Option_t* /*option*/)
{
    if (HasData(fMappedItemsMus))
    {
        FillMappedHistos();
    }
    if (HasData(fCalItemsMus))
    {
        FillCalHistos();
    }
    if (HasData(fHitItemsMus))
    {
        FillHitHistos();
    }
    fNEvents += 1;
}

void R3BMusicOnlineSpectra::FillMappedHistos()
{
    std::array<Signal, NbSignals> signals;
    MeanEnergy first;  // first half of the anodes
    MeanEnergy second; // second half of the anodes

    for (Int_t ihit = 0; ihit < fMappedItemsMus->GetEntriesFast(); ihit++)
    {
        const auto* hit = dynamic_cast<const R3BMusicMappedData*>(fMappedItemsMus->At(ihit));
        if (!hit || !IsValidAnode(hit->GetAnodeID(), NbSignals))
        {
            continue;
        }

        const auto anode = hit->GetAnodeID() - 1; // 0-based
        fh1_Musmap_mult->Fill(hit->GetAnodeID());

        auto& signal = signals[anode];
        signal.mult++;
        if (signal.energy == 0)
        {
            signal.energy = hit->GetEnergy(); // mult=1 !!!
        }
        if (signal.time == 0)
        {
            signal.time = hit->GetTime(); // mult=1 !!!
        }

        if (anode < NbAnodes)
        {
            fh1_Musmap_E[anode]->Fill(hit->GetEnergy());
            (anode < NbAnodes / 2 ? first : second).Add(hit->GetEnergy());
        }
    }

    const auto tref = signals[Tref].time;
    fh1_Mus_treftrigger->Fill(tref - signals[Ttrig].time);

    for (Int_t i = 0; i < NbSignals; i++)
    {
        fh2_Musmap_multhit->Fill(i + 1, signals[i].mult);
    }

    // Fill data only if there are trigger and TREF signals
    if (signals[Tref].mult != 1 || signals[Ttrig].mult != 1)
    {
        return;
    }

    for (Int_t i = 0; i < NbAnodes; i++)
    {
        const auto& signal = signals[i];
        if (signal.mult == 1)
        {
            fh1_Musmap_DT[i]->Fill(signal.time - tref);
            fh2_Mus_EneRawVsDriftTime[i]->Fill(signal.energy, signal.time - tref);
            // NOTE: the anodes with one hit are added twice, above and here
            (i < NbAnodes / 2 ? first : second).Add(signal.energy);
        }
    }

    for (Int_t i = 0; i < NbAnodes - 1; i++)
    {
        if (signals[i].mult == 1 && signals[i + 1].mult == 1)
        {
            fh2_Mus_DTvsDT[i]->Fill(signals[i].time - tref, signals[i + 1].time - tref);
        }
    }

    const auto total = (first.sum + second.sum) / (first.nbHits + second.nbHits);
    fh1_Mus_ESum[0]->Fill(first.Get());
    fh1_Mus_ESum[1]->Fill(second.Get());
    fh1_Mus_ESum[2]->Fill(total);
    fh2_Mus_ESum->Fill(first.Get(), second.Get());
    fh2_Mus_ESum_vs_DT->Fill(signals[5].time - tref, total);
    fh2_Mus_ESum_vs_diffDT->Fill((signals[6].time - tref) - (signals[0].time - tref), total);
}

void R3BMusicOnlineSpectra::FillCalHistos()
{
    for (Int_t ihit = 0; ihit < fCalItemsMus->GetEntriesFast(); ihit++)
    {
        const auto* hit = dynamic_cast<const R3BMusicCalData*>(fCalItemsMus->At(ihit));
        if (!hit || !IsValidAnode(hit->GetAnodeID(), NbAnodes))
        {
            continue;
        }
        fh1_Muscal_Pos[hit->GetAnodeID() - 1]->Fill(hit->GetDTime());
    }
}

void R3BMusicOnlineSpectra::FillHitHistos()
{
    for (Int_t ihit = 0; ihit < fHitItemsMus->GetEntriesFast(); ihit++)
    {
        const auto* hit = dynamic_cast<const R3BMusicHitData*>(fHitItemsMus->At(ihit));
        if (!hit)
        {
            continue;
        }
        const auto theta = hit->GetTheta() * 1000.; // in mrad
        fh1_Mushit_z->Fill(hit->GetZcharge());
        fh1_Mushit_theta->Fill(theta);
        fh2_Mushit_zvstheta->Fill(theta, hit->GetZcharge());
    }
}

void R3BMusicOnlineSpectra::FinishEvent()
{
    for (auto* items : { fMappedItemsMus, fCalItemsMus, fHitItemsMus })
    {
        if (items)
        {
            items->Clear();
        }
    }
}

void R3BMusicOnlineSpectra::FinishTask()
{
    if (fMappedItemsMus)
    {
        cMusMap_E->Write();
        cMusMap_DT->Write();
        cMusMap_DTvsDT->Write();
        cMusMap_EvsDT->Write();
        cMus_EsumvsDT->Write();
        cMusMap_ESum_vs_diffDT->Write();
        for (auto* hist : fh1_Mus_ESum)
        {
            hist->Write();
        }
        fh2_Mus_ESum->Write();
        fh1_Musmap_mult->Write();
        fh1_Mus_treftrigger->Write();
        fh2_Musmap_multhit->Write();
    }
    if (fCalItemsMus)
    {
        cMusCal_Pos->Write();
    }
    if (fHitItemsMus)
    {
        fh1_Mushit_z->Write();
        fh1_Mushit_theta->Write();
        fh2_Mushit_zvstheta->Write();
    }
}

ClassImp(R3BMusicOnlineSpectra)
