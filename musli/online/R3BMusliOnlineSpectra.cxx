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
 * This task should fill histograms with MUSIC online data
 */

#include "R3BMusliOnlineSpectra.h"
#include "R3BLogger.h"
#include "R3BMusliLayout.h"
#include "R3BMusliOnlineUtils.h"
#include "R3BShared.h"

#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRunOnline.h>

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TFolder.h>
#include <TH1D.h>
#include <TH1F.h>
#include <TH1I.h>
#include <TH2D.h>
#include <TH2F.h>
#include <TH2I.h>
#include <THttpServer.h>

#include <array>
#include <cmath>
#include <optional>

using namespace R3B::Musli;

namespace
{
    struct Pads
    {
        int nx;
        int ny;
    };

    // Division of the canvases with one pad per group, for each type of anodes
    constexpr std::array<Pads, NbTypes> PadsOfGroups{ { { 4, 2 }, { 2, 2 }, { 2, 1 }, { 0, 0 } } };

    // Division of the canvases with one pad per pair of consecutive groups, for each type of anodes
    constexpr std::array<Pads, NbTypes - 1> PadsOfPairs{ { { 4, 2 }, { 3, 1 }, { 0, 0 } } };

    // Creates the canvas "name + number of anodes" with one pad per group
    TCanvas* CreateGroupsCanvas(const char* name, int type)
    {
        const auto& pads = PadsOfGroups[type];
        return CreateCanvas(TString::Format("%s%d", name, AnodeTypes[type].nbAnodes), pads.nx, pads.ny);
    }

    // The canvases with only one histogram are not divided
    int GetPad(int index, int nbPads) { return nbPads > 1 ? index + 1 : 0; }

    // Creates one histogram for each pair of consecutive groups of the same type and draws them
    // in one canvas per type
    template <typename AddHist>
    std::vector<TH2I*> CreatePairs(std::vector<TCanvas*>& canvases,
                                   const char* canvasName,
                                   const char* data,
                                   int bins,
                                   double min,
                                   double max,
                                   AddHist addHist)
    {
        std::vector<TH2I*> hists;
        for (int i = 0; i < NbTypes - 1; i++)
        {
            const auto& type = AnodeTypes[i];
            const auto& pads = PadsOfPairs[i];
            auto* canvas = CreateCanvas(TString::Format("%s%d", canvasName, type.nbAnodes), pads.nx, pads.ny);
            canvases.push_back(canvas);

            for (int j = 0; j < type.nbGroups - 1; j++)
            {
                const int first = j * type.nbAnodes + 1;
                const auto name = TString::Format("fh2_Musli_%sa%da%d_vs_%sa%da%d",
                                                  data,
                                                  first,
                                                  first + type.nbAnodes - 1,
                                                  data,
                                                  first + type.nbAnodes,
                                                  first + 2 * type.nbAnodes - 1);
                const auto title = TString::Format("%sraw %s vs %sraw %s if mult==1",
                                                   data,
                                                   TitleOfAnodes(type, j).Data(),
                                                   data,
                                                   TitleOfAnodes(type, j + 1).Data());
                hists.push_back(R3B::root_owned<TH2I>(name, title, bins, min, max, bins, min, max));
                addHist(canvas, GetPad(j, type.nbGroups - 1), hists.back());
            }
        }
        return hists;
    }
} // namespace

R3BMusliOnlineSpectra::R3BMusliOnlineSpectra()
    : R3BMusliOnlineSpectra("MusliOnlineSpectra", 1)
{
}

R3BMusliOnlineSpectra::R3BMusliOnlineSpectra(const TString& name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

InitStatus R3BMusliOnlineSpectra::Init()
{
    R3BLOG(info, "");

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

    // get access to the MAPPED data of the MUSIC
    fMapItemsMusli = dynamic_cast<TClonesArray*>(mgr->GetObject("MusliMappedData"));
    if (!fMapItemsMusli)
    {
        R3BLOG(error, "MusliMappedData not found");
        return kFATAL;
    }

    // get access to the CAL data of the MUSIC
    fCalItemsMusli = dynamic_cast<TClonesArray*>(mgr->GetObject("MusliCalData"));
    R3BLOG_IF(info, !fCalItemsMusli, "No MusliCalData found");

    // get access to the HIT data of the MUSIC
    fHitItemsMusli = dynamic_cast<TClonesArray*>(mgr->GetObject("MusliHitData"));
    R3BLOG_IF(info, !fHitItemsMusli, "No MusliHitData found");

    // Create histograms for detectors
    CreateMappedHistos();
    CreateCalHistos();
    CreateHitHistos();

    // MAIN FOLDER-Musli
    auto* mainfolMusli = new TFolder("MusicLightIon", "Music Light Ion info"); // NOLINT, owned by FairRunOnline
    for (const auto* canvases : { &fMapCanvas, &fCalCanvas, &fHitCanvas, &fHitCanvas2D })
    {
        for (auto* canvas : *canvases)
        {
            mainfolMusli->Add(canvas);
        }
    }
    run->AddObject(mainfolMusli);

    // Register command to reset histograms
    run->GetHttpServer()->RegisterCommand("Reset_MusLI_HIST",
                                          TString::Format("/Objects/%s/->Reset_Histo()", GetName()));

    return kSUCCESS;
}

void R3BMusliOnlineSpectra::AddHist(TCanvas* canvas, Int_t pad, TH1* hist, const char* xTitle, const char* yTitle)
{
    DrawHist(canvas, pad, hist, xTitle, yTitle);
    fHistos.push_back(hist);
}

// -----   Histograms at MAPPED level   -----------------------------------------
void R3BMusliOnlineSpectra::CreateMappedHistos()
{
    // --- Multiplicities --- //
    auto* cMult = CreateCanvas("MusliMap_Mult", 2, 1);
    fMapCanvas.push_back(cMult);

    fh1_Muslimap_mult = R3B::root_owned<TH1I>("MultMapTot", "Total Multiplicity at MAPPED level", 20, -0.5, 19.5);
    AddHist(cMult, 1, fh1_Muslimap_mult, "fSignal", "Total Counts");

    fh2_Muslimap_mult = R3B::root_owned<TH2I>(
        "MultMapDist", "Multiplicity Distribution per fSignal at MAPPED level", 20, -0.5, 19.5, 50, -0.5, 49.5);
    AddHist(cMult, 2, fh2_Muslimap_mult, "fSignal", "Counts per Event");

    // --- Energies --- //
    for (int i = 0; i < NbTypes; i++)
    {
        const auto& type = AnodeTypes[i];
        auto* canvas = CreateGroupsCanvas("Musli_Emap", i);
        fMapCanvas.push_back(canvas);

        const TString prefix = type.nbAnodes < 8 ? "fh1_Musli_Emap_" : "fh1_Musli_Emap_mean_";
        for (int j = 0; j < type.nbGroups; j++)
        {
            fh1_Muslimap_E.push_back(R3B::root_owned<TH1I>(
                prefix + NameOfAnodes(type, j), "Eraw " + TitleOfAnodes(type, j) + " if mult==1", 64000, 0, 64000));
            AddHist(canvas, GetPad(j, type.nbGroups), fh1_Muslimap_E.back(), "Raw Energy [channels]", "Counts");
        }
    }

    // --- Energy vs Energy --- //
    fh2_Muslimap_EvsE = CreatePairs(fMapCanvas,
                                    "Musli_EvsEmap",
                                    "E",
                                    1280,
                                    0,
                                    64000,
                                    [this](TCanvas* canvas, int pad, TH1* hist)
                                    { AddHist(canvas, pad, hist, "Raw Energy [channel]", "Raw Energy [channel]"); });

    // --- Drift times --- //
    for (int i = 0; i < NbTypes; i++)
    {
        const auto& type = AnodeTypes[i];
        auto* canvas = CreateGroupsCanvas("Musli_DTmap", i);
        fMapCanvas.push_back(canvas);

        for (int j = 0; j < type.nbGroups; j++)
        {
            fh1_Muslimap_DT.push_back(R3B::root_owned<TH1I>("fh1_Musli_DTmap_mean_" + NameOfAnodes(type, j),
                                                            "DTraw " + TitleOfAnodes(type, j) + " if mult==1",
                                                            2500,
                                                            -15000,
                                                            35000));
            AddHist(canvas, GetPad(j, type.nbGroups), fh1_Muslimap_DT.back(), "Raw Drift Time [100ps]", "Counts");
        }
    }

    // --- Drift Time vs Drift Time --- //
    fh2_Muslimap_DTvsDT =
        CreatePairs(fMapCanvas,
                    "Musli_DTvsDTmap",
                    "DT",
                    1000,
                    -5000,
                    30000,
                    [this](TCanvas* canvas, int pad, TH1* hist)
                    { AddHist(canvas, pad, hist, "Raw Drift Time [100ps]", "Raw Drift Time [100ps]"); });

    // --- Energy vs Drift time --- //
    for (int i = 0; i < NbTypes; i++)
    {
        const auto& type = AnodeTypes[i];
        auto* canvas = CreateGroupsCanvas("Musli_EvsDTmap", i);
        fMapCanvas.push_back(canvas);

        for (int j = 0; j < type.nbGroups; j++)
        {
            fh2_Muslimap_EvsDT.push_back(
                R3B::root_owned<TH2I>("fh2_Musli_EvsDTmap_mean_" + NameOfAnodes(type, j),
                                      "Eraw vs DTraw " + TitleOfAnodes(type, j) + " if mult==1",
                                      1000,
                                      -5000,
                                      35000,
                                      1280,
                                      0,
                                      64000));
            AddHist(canvas,
                    GetPad(j, type.nbGroups),
                    fh2_Muslimap_EvsDT.back(),
                    "Raw Drift Time [100ps]",
                    "Raw Energy [channel]");
        }
    }

    // --- Mean Energy --- //
    auto* cEmean = CreateCanvas("MusliMap_Emean", 3, 3);
    fMapCanvas.push_back(cEmean);
    int pad = 0;
    for (int i = 0; i < NbTypes - 1; i++)
    {
        const auto nbAnodes = AnodeTypes[i].nbAnodes;
        fh1_Muslimap_Emean.push_back(R3B::root_owned<TH1F>(TString::Format("fh1_MusliMap_Emean_from_Emap%d", nbAnodes),
                                                           TString::Format("Mean Energy from Emap%d", nbAnodes),
                                                           64000,
                                                           0,
                                                           64000));
        AddHist(cEmean, ++pad, fh1_Muslimap_Emean.back(), "Energy [channels]", "Counts");
    }
    for (int i = 0; i < NbTypes - 1; i++)
    {
        for (int j = i + 1; j < NbTypes; j++)
        {
            const auto nameY = TString::Format("Emean%d", AnodeTypes[i].nbAnodes);
            const auto nameX = TString::Format(j < NbTypes - 1 ? "Emean%d" : "E%d", AnodeTypes[j].nbAnodes);
            fh2_Muslimap_EmeanVsEmean.push_back(R3B::root_owned<TH2F>(
                "fh2_MusliMap_" + nameY + "_vs_" + nameX, nameY + " vs " + nameX, 1280, 0, 64000, 1280, 0, 64000));
            AddHist(cEmean, ++pad, fh2_Muslimap_EmeanVsEmean.back(), "Energy [channels]", "Energy [channels]");
        }
    }

    // --- DeltaDT --- //
    auto* cDeltaDT = CreateCanvas("MusliMap_DeltaDT");
    fMapCanvas.push_back(cDeltaDT);
    fh1_Muslimap_DeltaDT =
        R3B::root_owned<TH1I>("fh1_MusliMap_DeltaDT", "Delta DTmap2 between first and last pair ", 3000, -1500, 1500);
    AddHist(cDeltaDT, 0, fh1_Muslimap_DeltaDT, "Delta Drift Time [100ps]", "Counts");

    // --- T[ch] - T[17]=Ttrig --- //
    auto* cTchTtrig = CreateCanvas("MusliMap_TchTtrig", 4, 4);
    fMapCanvas.push_back(cTchTtrig);
    for (const auto& type : AnodeTypes)
    {
        for (int j = 0; j < type.nbGroups; j++)
        {
            fh1_Muslimap_TchTtrig.push_back(
                R3B::root_owned<TH1D>("fh1_MusliMap_Traw_" + NameOfAnodes(type, j) + "_Ttrig",
                                      "DeltaT with respect to Ttrig, " + TitleOfAnodes(type, j) + " if mult==1",
                                      20000,
                                      -1000000,
                                      1000000));
            AddHist(cTchTtrig, type.first + j + 1, fh1_Muslimap_TchTtrig.back(), "Delta T [100ps]", "Counts");
        }
    }
    fh1_Muslimap_TrefTtrig =
        R3B::root_owned<TH1D>("fh1_MusliMap_Tref_Ttrig", "DeltaT = Tref - Ttrig if mult==1", 20000, -1000000, 1000000);
    AddHist(cTchTtrig, NbGroups + 1, fh1_Muslimap_TrefTtrig, "Delta T [100ps]", "Counts");
}

// -----   Histograms at CAL level   --------------------------------------------
void R3BMusliOnlineSpectra::CreateCalHistos()
{
    // --- Multiplicities --- //
    auto* cMult = CreateCanvas("MusliCal_Mult", 2, 1);
    fCalCanvas.push_back(cMult);

    fh1_Muslical_mult = R3B::root_owned<TH1I>("MultCalTot", "Total Multiplicity at CAL level", 17, -0.5, 16.5);
    AddHist(cMult, 1, fh1_Muslical_mult, "fSignal", "Total Counts");

    fh2_Muslical_mult = R3B::root_owned<TH2I>(
        "MultCalDist", "Multiplicity Distribution per fSignal at CAL level", 17, -0.5, 16.5, 50, -0.5, 49.5);
    AddHist(cMult, 2, fh2_Muslical_mult, "fSignal", "Counts per Event");

    // --- Energies --- //
    for (int i = 0; i < NbTypes; i++)
    {
        const auto& type = AnodeTypes[i];
        auto* canvas = CreateGroupsCanvas("Musli_Ecal", i);
        fCalCanvas.push_back(canvas);

        const TString prefix = type.nbAnodes < 8 ? "fh1_Musli_Ecal_" : "fh1_Musli_Ecal_mean_";
        for (int j = 0; j < type.nbGroups; j++)
        {
            fh1_Muslical_E.push_back(R3B::root_owned<TH1D>(
                prefix + NameOfAnodes(type, j), "Ecal " + TitleOfAnodes(type, j) + " if mult==1", 64000, 0, 64000));
            AddHist(canvas, GetPad(j, type.nbGroups), fh1_Muslical_E.back(), "Energy [channels]", "Counts");
        }
    }

    // --- Drift times --- //
    for (int i = 0; i < NbTypes; i++)
    {
        const auto& type = AnodeTypes[i];
        auto* canvas = CreateGroupsCanvas("Musli_DTcal", i);
        fCalCanvas.push_back(canvas);

        for (int j = 0; j < type.nbGroups; j++)
        {
            const auto name = "fh1_Musli_DTcal_mean_" + NameOfAnodes(type, j);
            const auto title = "DTcal " + TitleOfAnodes(type, j) + " if mult==1";
            // FIXME: the limits for the 16 anodes are those of the raw drift time, but the data are in mm
            fh1_Muslical_DT.push_back(type.nbAnodes == 16 ? R3B::root_owned<TH1D>(name, title, 5000, 10000, 35000)
                                                          : R3B::root_owned<TH1D>(name, title, 2000, -100, 100));
            AddHist(
                canvas, GetPad(j, type.nbGroups), fh1_Muslical_DT.back(), "Calibrated Drift Time in [mm]", "Counts");
        }
    }
}

// -----   Histograms at HIT level   --------------------------------------------
void R3BMusliOnlineSpectra::CreateHitHistos()
{
    auto* cE = CreateCanvas("Musli_Ehit", 2, 2);
    auto* cZ = CreateCanvas("Musli_Zcharge", 2, 2);
    auto* cTheta = CreateCanvas("Musli_Theta");
    fHitCanvas = { cE, cZ, cTheta };

    auto* cEvsX = CreateCanvas("Musli_EhitVsX", 2, 2);
    auto* cZvsX = CreateCanvas("Musli_ZchargeVsX", 2, 2);
    auto* cEvsTheta = CreateCanvas("Musli_EhitVsTheta", 2, 2);
    auto* cZvsTheta = CreateCanvas("Musli_ZchargeVsTheta", 2, 2);
    fHitCanvas2D = { cEvsX, cZvsX, cEvsTheta, cZvsTheta };

    for (int i = 0; i < NbTypes; i++)
    {
        const auto nbAnodes = AnodeTypes[i].nbAnodes;
        const auto titleE = TString::Format("Eaverage for data with nb anodes %02d if mult==1", nbAnodes);
        const auto titleZ = TString::Format("Z for data with nb anodes %02d if mult==1", nbAnodes);

        fh1_Muslihit_E.push_back(
            R3B::root_owned<TH1D>(TString::Format("fh1_Musli_Ehit_%d", nbAnodes), titleE, 64000, 0, 64000));
        AddHist(cE, i + 1, fh1_Muslihit_E.back(), "Energy [channels]", "Counts");

        fh1_Muslihit_Z.push_back(
            R3B::root_owned<TH1D>(TString::Format("fh1_Musli_Zcharge_%d", nbAnodes), titleZ, 3000, 0, 15));
        AddHist(cZ, i + 1, fh1_Muslihit_Z.back(), "Charge  [atomic number]", "Counts");

        fh2_Muslihit_EvsX.push_back(R3B::root_owned<TH2D>(
            TString::Format("fh2_Musli_EhitVsX%d", nbAnodes), titleE, 1000, -50, 50, 1600, 0, 64000));
        AddHist(cEvsX, i + 1, fh2_Muslihit_EvsX.back(), "X [mm]", "Energy [channels]");

        fh2_Muslihit_ZvsX.push_back(R3B::root_owned<TH2D>(
            TString::Format("fh2_Musli_Zcharge_%d_vs_X", nbAnodes), titleZ, 1000, -50, 50, 750, 0, 15));
        AddHist(cZvsX, i + 1, fh2_Muslihit_ZvsX.back(), "X [mm]", "Charge  [atomic number]");

        fh2_Muslihit_EvsTheta.push_back(R3B::root_owned<TH2D>(
            TString::Format("fh2_Musli_EhitVsTheta%d", nbAnodes), titleE, 1000, -0.05, 0.05, 1600, 0, 64000));
        AddHist(cEvsTheta, i + 1, fh2_Muslihit_EvsTheta.back(), "Theta [rad]", "Energy [channels]");

        fh2_Muslihit_ZvsTheta.push_back(R3B::root_owned<TH2D>(
            TString::Format("fh2_Musli_Zcharge_%d_vs_Theta", nbAnodes), titleZ, 1000, -0.05, 0.05, 750, 0, 15));
        AddHist(cZvsTheta, i + 1, fh2_Muslihit_ZvsTheta.back(), "Theta [rad]", "Charge  [atomic number]");
    }

    fh1_Muslihit_Theta =
        R3B::root_owned<TH1D>("fh1_Musli_Theta", "Theta for data with nb_anodes = 2 if mult==1", 1000, -0.05, 0.05);
    AddHist(cTheta, 0, fh1_Muslihit_Theta, "Theta [rad]", "Counts");
}

void R3BMusliOnlineSpectra::Reset_Histo()
{
    R3BLOG(info, "");
    for (auto* hist : fHistos)
    {
        hist->Reset();
    }
}

void R3BMusliOnlineSpectra::Exec(Option_t* /*option*/)
{
    if (HasData(fMapItemsMusli))
    {
        FillMappedHistos();
    }
    if (HasData(fCalItemsMusli))
    {
        FillCalHistos();
    }
    if (HasData(fHitItemsMusli))
    {
        FillHitHistos();
    }
    fNEvents += 1;
}

void R3BMusliOnlineSpectra::FillMappedHistos()
{
    const auto signals = ReadMappedData(*fMapItemsMusli);

    // hot fix for s091 and s118 with a bad cable for Tref: we take the first hit
    const auto nTref = signals[Tref].mult;
    const UInt_t tref = (nTref == 1 || nTref == 2) ? signals[Tref].time : 0;
    const UInt_t ttrig = (signals[Ttrig].mult == 1) ? signals[Ttrig].time : 0;

    // multiplicities
    for (int i = 0; i < NbSignals; i++)
    {
        for (int hit = 0; hit < signals[i].mult; hit++)
        {
            fh1_Muslimap_mult->Fill(i + 1);
        }
        if (i >= NbGroups && signals[i].mult == 1)
        {
            fh1_Muslimap_mult->Fill(i + 1);
        }
        fh2_Muslimap_mult->Fill(i + 1, signals[i].mult);
    }

    // calculate drift time (and DeltaT to check searching window) and fill mapped data histo
    std::array<Int_t, NbGroups> dt{};
    for (int i = 0; i < NbGroups; i++)
    {
        const auto& signal = signals[i];
        if (signal.mult != 1)
        {
            continue;
        }

        fh1_Muslimap_E[i]->Fill(signal.energy);
        if (ttrig > 0)
        {
            // NOTE: difference of unsigned integers, the negative values go to the overflow bin
            fh1_Muslimap_TchTtrig[i]->Fill(signal.time - ttrig);
        }
        if (tref > 0)
        {
            dt[i] = static_cast<Int_t>(signal.time - tref);
            fh1_Muslimap_DT[i]->Fill(dt[i]);
            fh2_Muslimap_EvsDT[i]->Fill(dt[i], signal.energy);
            if (ttrig > 0)
            {
                fh1_Muslimap_TrefTtrig->Fill(tref - ttrig);
            }
        }
    }

    // correlations between consecutive groups of the same type
    int pair = 0;
    for (const auto& type : AnodeTypes)
    {
        for (int i = type.first; i < type.first + type.nbGroups - 1; i++, pair++)
        {
            if (signals[i].mult == 1 && signals[i + 1].mult == 1)
            {
                fh2_Muslimap_EvsE[pair]->Fill(signals[i + 1].energy, signals[i].energy);
                if (tref > 0)
                {
                    fh2_Muslimap_DTvsDT[pair]->Fill(dt[i + 1], dt[i]);
                }
            }
        }
    }

    // difference between the first and the last groups of 2 anodes
    if (signals[0].mult == 1 && signals[7].mult == 1 && dt[0] > 0 && dt[7] > 0)
    {
        fh1_Muslimap_DeltaDT->Fill(dt[7] - dt[0]);
    }

    // mean energy of each type, only if all its groups have one hit
    std::array<std::optional<Float_t>, NbTypes> emean;
    for (int i = 0; i < NbTypes; i++)
    {
        const auto& type = AnodeTypes[i];
        Float_t sum = 0.;
        int nbGroups = 0;
        for (int j = type.first; j < type.first + type.nbGroups; j++)
        {
            if (signals[j].mult == 1)
            {
                sum += signals[j].energy;
                nbGroups++;
            }
        }
        if (nbGroups == type.nbGroups)
        {
            emean[i] = sum / static_cast<Float_t>(nbGroups);
        }
    }

    int corr = 0;
    for (int i = 0; i < NbTypes - 1; i++)
    {
        if (emean[i])
        {
            fh1_Muslimap_Emean[i]->Fill(*emean[i]);
        }
        for (int j = i + 1; j < NbTypes; j++, corr++)
        {
            // the mean energy has to be positive, except for the correlations with the 16 anodes
            if (emean[i] && emean[j] && (*emean[i] > 0 || j == NbTypes - 1))
            {
                fh2_Muslimap_EmeanVsEmean[corr]->Fill(*emean[j], *emean[i]);
            }
        }
    }
}

void R3BMusliOnlineSpectra::FillCalHistos()
{
    const auto signals = ReadCalData(*fCalItemsMusli);
    for (int i = 0; i < NbGroups; i++)
    {
        const auto& signal = signals[i];
        for (int hit = 0; hit < signal.mult; hit++)
        {
            fh1_Muslical_mult->Fill(i + 1);
        }
        if (signal.mult == 1)
        {
            fh1_Muslical_E[i]->Fill(signal.energy);
            fh1_Muslical_DT[i]->Fill(signal.dt);
        }
        fh2_Muslical_mult->Fill(i + 1, signal.mult);
    }
}

void R3BMusliOnlineSpectra::FillHitHistos()
{
    const auto types = ReadHitData(*fHitItemsMusli);
    const auto theta = types[0].theta; // theta is only available for the groups of 2 anodes
    for (int i = 0; i < NbTypes; i++)
    {
        const auto& hit = types[i];
        if (hit.mult != 1)
        {
            continue;
        }
        fh1_Muslihit_E[i]->Fill(hit.energy);
        fh1_Muslihit_Z[i]->Fill(hit.charge);
        fh2_Muslihit_EvsX[i]->Fill(hit.xpos, hit.energy);
        fh2_Muslihit_ZvsX[i]->Fill(hit.xpos, hit.charge);
        if (!std::isnan(theta))
        {
            fh2_Muslihit_EvsTheta[i]->Fill(theta, hit.energy);
            fh2_Muslihit_ZvsTheta[i]->Fill(theta, hit.charge);
        }
        if (i == 0)
        {
            fh1_Muslihit_Theta->Fill(theta);
        }
    }
}

void R3BMusliOnlineSpectra::FinishEvent()
{
    for (auto* items : { fMapItemsMusli, fCalItemsMusli, fHitItemsMusli })
    {
        if (items)
        {
            items->Clear();
        }
    }
}

void R3BMusliOnlineSpectra::FinishTask()
{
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
    write(fMapItemsMusli, fMapCanvas);
    write(fCalItemsMusli, fCalCanvas);
    write(fHitItemsMusli, fHitCanvas);
}

ClassImp(R3BMusliOnlineSpectra)
