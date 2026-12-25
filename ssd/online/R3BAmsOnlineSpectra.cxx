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
// -----                  R3BAmsOnlineSpectra             -----
// -----    Created 22/07/18  by J.L. Rodriguez-Sanchez   -----
// -----           Fill AMS online histograms             -----
// ------------------------------------------------------------

/*
 * This task should fill histograms with AMS online data
 */

#include "R3BAmsOnlineSpectra.h"
#include "R3BAmsHitData.h"
#include "R3BAmsLayout.h"
#include "R3BAmsMappedData.h"
#include "R3BAmsMappingPar.h"
#include "R3BAmsStripCalData.h"
#include "R3BLogger.h"
#include "R3BShared.h"

#include <FairRootManager.h>
#include <FairRunOnline.h>
#include <FairRuntimeDb.h>

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TFolder.h>
#include <TH1F.h>
#include <TH2F.h>
#include <THttpServer.h>
#include <TMath.h>

#include <algorithm>

using namespace R3B::Ams;

namespace
{
    // The canvas is divided in nx * ny pads, or not divided by default
    TCanvas* CreateCanvas(const char* name, const char* title, int nx = 0, int ny = 0)
    {
        auto* canvas = new TCanvas(name, title, 10, 10, 500, 500); // NOLINT, owned by ROOT
        if (nx > 0 && ny > 0)
        {
            canvas->Divide(nx, ny);
        }
        return canvas;
    }

    void SetTitles(TH1* hist, const char* xTitle, const char* yTitle)
    {
        hist->GetXaxis()->SetTitle(xTitle);
        hist->GetYaxis()->SetTitle(yTitle);
        hist->GetXaxis()->CenterTitle(true);
        hist->GetYaxis()->CenterTitle(true);
    }

    void SetOffsets(TH1* hist, Float_t xOffset, Float_t yOffset)
    {
        hist->GetXaxis()->SetTitleOffset(xOffset);
        hist->GetYaxis()->SetTitleOffset(yOffset);
    }

    void DrawInPad(TCanvas* canvas, Int_t pad, TH1* hist, const char* option)
    {
        canvas->cd(pad);
        hist->Draw(option);
    }

    bool HasData(const TClonesArray* items) { return items && items->GetEntriesFast() > 0; }

    // Hit with the maximum energy in a detector
    struct MaxHit
    {
        Float_t energy = 0.;
        Float_t theta = 0.; // at 0 degrees we have nothing!
        Float_t phi = 90.;  // at 90 degrees we have nothing!
    };

    // Range of energy for the strips
    constexpr Int_t NbBinsE = 200;
    constexpr Double_t MinE = 0.;
    constexpr Double_t MaxE = 3500.;
} // namespace

R3BAmsOnlineSpectra::R3BAmsOnlineSpectra()
    : R3BAmsOnlineSpectra("AmsOnlineSpectra", 1)
{
}

R3BAmsOnlineSpectra::R3BAmsOnlineSpectra(const TString& name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

void R3BAmsOnlineSpectra::SetParContainers()
{
    // Parameter Container
    // Reading amsMappingPar from FairRuntimeDb
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fMap_Par = dynamic_cast<R3BAmsMappingPar*>(rtdb->getContainer("amsMappingPar"));
    if (!fMap_Par)
    {
        R3BLOG(error, "Couldn't get handle on amsMappingPar container");
    }
    else
    {
        R3BLOG(info, "amsMappingPar container open");
    }
}

void R3BAmsOnlineSpectra::SetParameter()
{
    //--- Parameter Container ---
    fNbDet = fMap_Par->GetNumDets(); // Number of detectors
    R3BLOG(info, "Nb of detectors: " << fNbDet);
}

InitStatus R3BAmsOnlineSpectra::Init()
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

    // get access to Mapped data
    fMappedItemsAms = dynamic_cast<TClonesArray*>(mgr->GetObject("AmsMappedData"));
    if (!fMappedItemsAms)
    {
        R3BLOG(fatal, "AmsMappedData not found");
        return kFATAL;
    }

    // get access to Cal data
    fCalItemsAms = dynamic_cast<TClonesArray*>(mgr->GetObject("AmsStripCalData"));
    R3BLOG_IF(warn, !fCalItemsAms, "AmsStripCalData not found");

    // get access to Hit data
    fHitItemsAms = dynamic_cast<TClonesArray*>(mgr->GetObject("AmsHitData"));
    R3BLOG_IF(warn, !fHitItemsAms, "AmsHitData not found");

    if (!fMap_Par)
    {
        R3BLOG(fatal, "amsMappingPar container not found");
        return kFATAL;
    }
    SetParameter();

    // create histograms of all detectors
    CreateCanvases();
    CreateMappedHistos();
    CreateCalHistos();
    CreateHitHistos();
    if (HasTwoLayers())
    {
        CreateCorrelationHistos();
    }

    // MAIN FOLDER-AMS
    auto* mainfolAms = new TFolder("AMS", "AMS info"); // NOLINT, owned by FairRunOnline

    // Folder for mapped data
    mainfolAms->AddFolder("Map", "Map AMS info")->Add(cMap);

    // Folder for cal data
    if (fCalItemsAms)
    {
        auto* calfolAms = mainfolAms->AddFolder("Cal", "Cal AMS info");
        calfolAms->Add(cCalL);
        calfolAms->Add(cCalR);
    }

    // Folder for hit data
    if (fHitItemsAms)
    {
        auto* hitfolAms = mainfolAms->AddFolder("Hit", "Hit AMS info");
        for (auto* canvas : cHit)
        {
            hitfolAms->Add(canvas);
        }

        // Experiment s455
        if (HasTwoLayers())
        {
            auto* corfolAms = mainfolAms->AddFolder("Correlations_per_side", "Hit AMS info for correlations per side");
            for (auto* canvas : { cHitAngles, cHitThetaCor, cHitPhiCor, cHitEnergyCor })
            {
                corfolAms->Add(canvas);
            }
        }
    }
    run->AddObject(mainfolAms);

    // Register command to reset histograms
    run->GetHttpServer()->RegisterCommand("Reset_AMS", TString::Format("/Objects/%s/->Reset_AMS_Histo()", GetName()));

    return kSUCCESS;
}

void R3BAmsOnlineSpectra::CreateCanvases()
{
    cMap = CreateCanvas("AMS_mapped", "mapped info", (fNbDet + 1) / 2, 2);
    cCalR = CreateCanvas("AMS_cal_Right", "Cal info right-side", 2, (fNbDet + 1) / 2);
    cCalL = CreateCanvas("AMS_cal_Left", "Cal info left-side", 2, (fNbDet + 1) / 2);

    const auto names = HasTwoLayers() ? std::vector<TString>{ "right_layer1", "right_layer2_top", "right_layer2_bottom",
                                                              "left_layer1",  "left_layer2_top",  "left_layer2_bottom" }
                                      : std::vector<TString>{ "left", "top", "bottom", "right" };
    for (Int_t i = 0; i < fNbDet; i++)
    {
        const auto name = i < static_cast<Int_t>(names.size()) ? names[i] : TString::Format("%d", i + 1);
        cHit.push_back(CreateCanvas("AMS_hit_" + name, "Hit info", 2, 2));
    }

    if (HasTwoLayers())
    {
        cHitAngles = CreateCanvas("AMS_Theta_vs_Phi", "Theta vs Phi per layer", 2, 1);
        cHitEnergyCor = CreateCanvas("AMS_E-inner_vs_E-outer", "Energy-inner vs Energy-outer per side", 2, 1);
        cHitThetaCor = CreateCanvas("AMS_Theta-inner_vs_Theta-outer", "Theta-inner vs Theta-outer per side", 2, 2);
        cHitPhiCor = CreateCanvas("AMS_Phi-inner_vs_Phi-outer", "Phi-inner vs Phi-outer per side", 2, 1);
    }
}

// -----   Histograms at MAPPED level   -----------------------------------------
void R3BAmsOnlineSpectra::CreateMappedHistos()
{
    // one histo per detector
    for (Int_t i = 0; i < fNbDet; i++)
    {
        auto* hist = R3B::root_owned<TH2F>(TString::Format("fh_Ams_energy_allStrips_%d", i + 1),
                                           TString::Format("Energy vs strip number for AMS Det: %d", i + 1),
                                           NbStrips,
                                           0,
                                           NbStrips,
                                           NbBinsE,
                                           MinE,
                                           MaxE);
        SetTitles(hist, "Strip number", "Energy [channels]");
        hist->GetYaxis()->SetTitleOffset(1.4);
        DrawInPad(cMap, i + 1, hist, "col");
        fh_Ams_energy_allStrips.push_back(hist);
        fHistos.push_back(hist);
    }
}

// -----   Histograms at CAL level   --------------------------------------------
void R3BAmsOnlineSpectra::CreateCalHistos()
{
    // two histos per detector, the first half of the detectors is at the right
    const auto nbRight = fNbDet / 2;
    for (Int_t i = 0; i < fNbDet; i++)
    {
        for (Int_t side = 0; side < NbSides; side++)
        {
            const auto nbStrips = side == SideS ? NbStripsS : NbStripsK;
            auto* hist = R3B::root_owned<TH2F>(
                TString::Format("fh_Ams_energy_allCalStrips_%d", i * NbSides + side),
                TString::Format(
                    "Cal_Energy vs strip number for AMS Det %d and Side-%s", i + 1, side == SideS ? "S" : "K"),
                nbStrips,
                0,
                nbStrips,
                NbBinsE,
                MinE,
                MaxE);
            SetTitles(hist, "Strip number", "Energy [channels]");
            hist->GetYaxis()->SetTitleSize(0.06);
            hist->GetYaxis()->SetTitleOffset(0.85);
            const bool isRight = i < nbRight;
            DrawInPad(isRight ? cCalR : cCalL, (isRight ? i : i - nbRight) * NbSides + side + 1, hist, "col");
            fh_Ams_energy_allCalStrips.push_back(hist);
            fHistos.push_back(hist);
        }
    }
}

// -----   Histograms at HIT level   --------------------------------------------
void R3BAmsOnlineSpectra::CreateHitHistos()
{
    for (Int_t i = 0; i < fNbDet; i++)
    {
        const auto det = i + 1;
        auto* multS = R3B::root_owned<TH1F>(TString::Format("fh_Ams_hit_Mul_%d", det),
                                            TString::Format("Multiplicity Det %d (blue: S-side, red: K-side)", det),
                                            50,
                                            -0.5,
                                            49.5);
        SetTitles(multS, "Multiplicity", "Counts");
        SetOffsets(multS, 1.1, 1.1);
        DrawInPad(cHit[i], 1, multS, "");
        auto* multK = R3B::root_owned<TH1F>(TString::Format("fh_Ams_hit_MulK_%d", det), "", 50, -0.5, 49.5);
        multK->SetLineColor(2);
        multK->Draw("same");
        fh_Ams_hit_Mul.push_back({ multS, multK });

        auto* pos = R3B::root_owned<TH2F>(TString::Format("fh_Ams_hit_Pos_%d", det),
                                          TString::Format("S-side vs K-side for AMS Det %d", det),
                                          350,
                                          0,
                                          70.,
                                          200,
                                          0,
                                          40.);
        SetTitles(pos, "S-side [mm]", "K-side [mm]");
        SetOffsets(pos, 1.1, 1.1);
        DrawInPad(cHit[i], 2, pos, "col");
        fh_Ams_hit_Pos.push_back(pos);

        auto* energies = R3B::root_owned<TH2F>(TString::Format("fh_Ams_hit_Energies_%d", det),
                                               TString::Format("Energy_S vs Energy_K for AMS Det %d", det),
                                               2000,
                                               0,
                                               1000.,
                                               2000,
                                               0,
                                               1000.);
        SetTitles(energies, "Energy_S [ADC units]", "Energy_K [ADC units]");
        SetOffsets(energies, 1.1, 1.2);
        DrawInPad(cHit[i], 3, energies, "col");
        fh_Ams_hit_E.push_back(energies);

        auto* energyVsTheta = R3B::root_owned<TH2F>(TString::Format("fh_Ams_hit_Energy_vs_theta_%d", det),
                                                    TString::Format("Energy_S vs Theta for AMS Det %d", det),
                                                    300,
                                                    0.,
                                                    90.,
                                                    500,
                                                    0.,
                                                    1000.);
        SetTitles(energyVsTheta, "Theta [degrees]", "Energy_S [ADC units]");
        SetOffsets(energyVsTheta, 1.1, 1.1);
        DrawInPad(cHit[i], 4, energyVsTheta, "col");
        fh_Ams_hit_E_theta.push_back(energyVsTheta);

        fHistos.insert(fHistos.end(), { multS, multK, pos, energies, energyVsTheta });
    }
}

// -----   Correlations between layers for the experiment s455   ----------------
void R3BAmsOnlineSpectra::CreateCorrelationHistos()
{
    // two layers: inner (1) and outer (2)
    for (Int_t i = 0; i < 2; i++)
    {
        const auto* layer = i == 0 ? "inner" : "outer";
        auto* hist = R3B::root_owned<TH2F>(TString::Format("fh2_Ams_theta_vs_phi_layer_%d", i + 1),
                                           TString::Format("AMS: theta vs phi for layer %d (%s)", i + 1, layer),
                                           90,
                                           0.,
                                           90.,
                                           180,
                                           -180.,
                                           180.);
        SetTitles(hist, "Theta [degrees]", "Phi [degrees]");
        SetOffsets(hist, 1.1, 1.1);
        DrawInPad(cHitAngles, i + 1, hist, "COLZ");
        fh2_ams_theta_phi[i] = hist;
        fHistos.push_back(hist);
    }

    // two sides: right (1) and left (2)
    for (Int_t i = 0; i < 2; i++)
    {
        const auto* side = i == 0 ? "right" : "left";

        // Energy correlations per side
        auto* energies = R3B::root_owned<TH2F>(TString::Format("fh2_Ams_Einner_vs_Eouter_%s", side),
                                               TString::Format("AMS: E-inner vs E-outer for %s side", side),
                                               500,
                                               0.,
                                               1000.,
                                               500,
                                               0.,
                                               1000.);
        SetTitles(energies, "E-inner [ADC units]", "E-outer [ADC units]");
        SetOffsets(energies, 1.1, 1.4);
        DrawInPad(cHitEnergyCor, i + 1, energies, "COLZ");
        fh2_ams_e1_e2[i] = energies;
        fHistos.push_back(energies);

        // Theta correlations per side, with the outer detectors up (0) and down (1)
        for (Int_t j = 0; j < 2; j++)
        {
            const auto* outer = j == 0 ? "up" : "down";
            auto* thetas =
                R3B::root_owned<TH2F>(TString::Format("fh2_Ams_#thetainner_vs_#thetaouter%s_%s", outer, side),
                                      TString::Format("AMS: #theta-inner vs #theta-outer-%s for %s side", outer, side),
                                      90,
                                      0.,
                                      90.,
                                      90,
                                      0.,
                                      90.);
            SetTitles(thetas, "#theta-inner [degrees]", "#theta-outer [degrees]");
            SetOffsets(thetas, 1., 1.5);
            DrawInPad(cHitThetaCor, i * 2 + j + 1, thetas, "COLZ");
            fh2_ams_theta1_theta2[i + 2 * j] = thetas;
            fHistos.push_back(thetas);
        }

        // Phi correlations per side
        const auto minPhi = i == 0 ? 90. : -180.;
        const auto maxPhi = i == 0 ? 270. : 180.;
        auto* phis = R3B::root_owned<TH2F>(TString::Format("fh2_Ams_#phiinner_vs_#phiouter_%s", side),
                                           TString::Format("AMS: #phi-inner vs #phi-outer for %s side", side),
                                           180,
                                           minPhi,
                                           maxPhi,
                                           180,
                                           minPhi,
                                           maxPhi);
        SetTitles(phis, "#phi-inner [degrees]", "#phi-outer [degrees]");
        SetOffsets(phis, 1., 1.5);
        DrawInPad(cHitPhiCor, i + 1, phis, "COLZ");
        fh2_ams_phi1_phi2[i] = phis;
        fHistos.push_back(phis);
    }
}

void R3BAmsOnlineSpectra::Reset_AMS_Histo()
{
    R3BLOG(info, "");
    for (auto* hist : fHistos)
    {
        hist->Reset();
    }
}

void R3BAmsOnlineSpectra::Exec(Option_t* /*option*/)
{
    if (HasData(fMappedItemsAms))
    {
        FillMappedHistos();
    }
    if (HasData(fCalItemsAms))
    {
        FillCalHistos();
    }
    if (HasData(fHitItemsAms))
    {
        FillHitHistos();
    }
    fNEvents += 1;
}

void R3BAmsOnlineSpectra::FillMappedHistos()
{
    for (Int_t ihit = 0; ihit < fMappedItemsAms->GetEntriesFast(); ihit++)
    {
        const auto* hit = dynamic_cast<const R3BAmsMappedData*>(fMappedItemsAms->At(ihit));
        if (hit && IsInRange(hit->GetDetectorId(), fNbDet))
        {
            fh_Ams_energy_allStrips[hit->GetDetectorId()]->Fill(hit->GetStripId(), hit->GetEnergy());
        }
    }
}

void R3BAmsOnlineSpectra::FillCalHistos()
{
    for (Int_t ihit = 0; ihit < fCalItemsAms->GetEntriesFast(); ihit++)
    {
        const auto* hit = dynamic_cast<const R3BAmsStripCalData*>(fCalItemsAms->At(ihit));
        if (hit && IsInRange(hit->GetDetId(), fNbDet) && IsInRange(hit->GetSideId(), NbSides))
        {
            fh_Ams_energy_allCalStrips[hit->GetDetId() * NbSides + hit->GetSideId()]->Fill(hit->GetStripId(),
                                                                                           hit->GetEnergy());
        }
    }
}

void R3BAmsOnlineSpectra::FillHitHistos()
{
    std::vector<std::array<Int_t, NbSides>> mult(fNbDet, { 0, 0 });
    std::vector<MaxHit> maxHits(fNbDet); // just look for the max. energy per detector

    for (Int_t ihit = 0; ihit < fHitItemsAms->GetEntriesFast(); ihit++)
    {
        const auto* hit = dynamic_cast<const R3BAmsHitData*>(fHitItemsAms->At(ihit));
        if (!hit || !IsInRange(hit->GetDetId(), fNbDet))
        {
            continue;
        }

        const auto det = hit->GetDetId();
        const auto theta = hit->GetTheta() * TMath::RadToDeg();
        const auto phi = hit->GetPhi() * TMath::RadToDeg();
        fh_Ams_hit_Pos[det]->Fill(hit->GetPos_S(), hit->GetPos_K());
        fh_Ams_hit_E[det]->Fill(hit->GetEnergyS(), hit->GetEnergyK());
        fh_Ams_hit_E_theta[det]->Fill(theta, hit->GetEnergyS());
        mult[det] = { hit->GetMulS(), hit->GetMulK() };

        if (HasTwoLayers())
        {
            const bool isInner = det == 0 || det == 3;
            fh2_ams_theta_phi[isInner ? 0 : 1]->Fill(theta, phi);

            auto& maxHit = maxHits[det];
            if (maxHit.energy < hit->GetEnergyS())
            {
                maxHit.energy = static_cast<Float_t>(hit->GetEnergyS());
                maxHit.theta = static_cast<Float_t>(theta);
                // The detectors at the right (0, 1 and 2) are around 180 degrees
                const bool isShifted = det <= 2 && hit->GetPhi() < 0.;
                maxHit.phi =
                    static_cast<Float_t>(isShifted ? (TMath::Pi() + hit->GetPhi()) * TMath::RadToDeg() + 180. : phi);
            }
        }
    }

    for (Int_t i = 0; i < fNbDet; i++)
    {
        for (Int_t side = 0; side < NbSides; side++)
        {
            fh_Ams_hit_Mul[i][side]->Fill(mult[i][side]);
        }
    }

    if (HasTwoLayers())
    {
        // For each side: right (detectors 0, 1 and 2) and left (3, 4 and 5)
        for (Int_t side = 0; side < 2; side++)
        {
            const auto& inner = maxHits[3 * side];
            const auto maxOuter = std::max(maxHits[3 * side + 1].energy, maxHits[3 * side + 2].energy);
            for (Int_t j = 0; j < 2; j++) // up and down
            {
                const auto& outer = maxHits[3 * side + 1 + j];
                if (inner.energy > 0. && outer.energy > 0.)
                {
                    fh2_ams_e1_e2[side]->Fill(inner.energy, maxOuter);
                    fh2_ams_theta1_theta2[side + 2 * j]->Fill(inner.theta, outer.theta);
                    fh2_ams_phi1_phi2[side]->Fill(inner.phi, outer.phi);
                }
            }
        }
    }
}

void R3BAmsOnlineSpectra::FinishEvent()
{
    for (auto* items : { fMappedItemsAms, fCalItemsAms, fHitItemsAms })
    {
        if (items)
        {
            items->Clear();
        }
    }
}

void R3BAmsOnlineSpectra::FinishTask()
{
    if (fMappedItemsAms)
    {
        cMap->Write();
    }
    if (fCalItemsAms)
    {
        cCalR->Write();
        cCalL->Write();
    }
    if (fHitItemsAms)
    {
        for (auto* canvas : cHit)
        {
            canvas->Write();
        }
        // Only for experiment s455
        if (HasTwoLayers())
        {
            cHitAngles->Write();
            cHitThetaCor->Write();
            cHitPhiCor->Write();
            cHitEnergyCor->Write();
        }
    }
}

ClassImp(R3BAmsOnlineSpectra)
