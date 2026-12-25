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

// --------------------------------------------------------------
// -----       R3BAmsCalifaCorrelatedOnlineSpectra             --
// -----    Created 17/02/19  by J.L. Rodriguez-Sanchez        --
// ----- Fill AMS and CALIFA correlations in online histograms --
// --------------------------------------------------------------

/*
 *  This tasks reads hit data from AMS and califa detectors and plots
 *  online histograms
 */

#include "R3BAmsCalifaCorrelatedOnlineSpectra.h"
#include "R3BAmsHitData.h"
#include "R3BAmsLayout.h"
#include "R3BCalifaClusterData.h"
#include "R3BLogger.h"
#include "R3BLosCalData.h"
#include "R3BShared.h"

#include <FairRootManager.h>
#include <FairRunOnline.h>

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TFolder.h>
#include <TH1F.h>
#include <TH2F.h>
#include <THttpServer.h>
#include <TMath.h>
#include <TRandom.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
    // The canvas is divided in nx * ny pads, or not divided by default
    TCanvas* CreateCanvas(const char* name,
                          const char* title,
                          int nx = 0,
                          int ny = 0,
                          int width = 500,
                          int height = 500)
    {
        auto* canvas = new TCanvas(name, title, 10, 10, width, height); // NOLINT, owned by ROOT
        if (nx > 0 && ny > 0)
        {
            canvas->Divide(nx, ny);
        }
        return canvas;
    }

    void SetAxes(TH1* hist, const char* xTitle, const char* yTitle, Float_t yOffset)
    {
        hist->GetXaxis()->SetTitle(xTitle);
        hist->GetYaxis()->SetTitle(yTitle);
        hist->GetYaxis()->SetTitleOffset(yOffset);
        hist->GetXaxis()->CenterTitle(true);
        hist->GetYaxis()->CenterTitle(true);
    }

    bool HasData(const TClonesArray* items) { return items && items->GetEntriesFast() > 0; }

    Double_t ToDegrees(Double_t angle) { return angle / TMath::Pi() * 180.; }

    // Phi in degrees, from 0 to 360
    Double_t GetPhi360(const TVector3& position)
    {
        const auto phi = position.Phi();
        return ToDegrees(phi < 0 ? phi + 2. * TMath::Pi() : phi);
    }

    // Times of the LOS photomultipliers: lt=0, l=1, lb=2, b=3, rb=4, r=5, rt=6, t=7
    constexpr Int_t NbPmts = 8;
    using LosTimes = std::array<Double_t, NbPmts>;

    bool IsComplete(const LosTimes& times)
    {
        return std::all_of(times.begin(), times.end(), [](Double_t time) { return time > 0.; });
    }

    Double_t GetLosX(const LosTimes& times) { return (times[5] + times[6]) / 2. - (times[1] + times[2]) / 2.; }
    Double_t GetLosY(const LosTimes& times) { return (times[7] + times[0]) / 2. - (times[3] + times[4]) / 2.; }
} // namespace

R3BAmsCalifaCorrelatedOnlineSpectra::R3BAmsCalifaCorrelatedOnlineSpectra()
    : R3BAmsCalifaCorrelatedOnlineSpectra("AmsCalifaOnlineSpectra", 1)
{
}

R3BAmsCalifaCorrelatedOnlineSpectra::R3BAmsCalifaCorrelatedOnlineSpectra(const TString& name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

InitStatus R3BAmsCalifaCorrelatedOnlineSpectra::Init()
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

    // get access to the data, any of them can be missing
    const auto getArray = [mgr](const char* name)
    {
        auto* array = dynamic_cast<TClonesArray*>(mgr->GetObject(name));
        R3BLOG_IF(info, !array, name << " not found");
        return array;
    };
    fHitItemsAms = getArray("AmsHitData");
    fHitItemsCalifa = getArray("CalifaClusterData");
    fCalItemsLos = getArray("LosCal");

    // create histograms of all detectors
    CreateHistos();

    // MAIN FOLDER-AMS-CALIFA
    auto* mainfolAmsCal =
        new TFolder("LOS_AMS_CALIFA", "LOS, AMS and CALIFA correlations"); // NOLINT, owned by FairRunOnline
    for (auto* canvas : { cAMSangles, cHitone, cHittwo, cHitPhis, cMap1, cMap2, cMap1e, cMap2e, cLos })
    {
        mainfolAmsCal->Add(canvas);
    }
    run->AddObject(mainfolAmsCal);

    // Register command to reset histograms
    run->GetHttpServer()->RegisterCommand("Reset_LOS_AMS_CALIFA",
                                          TString::Format("/Objects/%s/->Reset_AMS_CALIFA_Histo()", GetName()));

    return kSUCCESS;
}

void R3BAmsCalifaCorrelatedOnlineSpectra::CreateHistos()
{
    cAMSangles = CreateCanvas("AMS_Theta_vs_Phi", "Theta vs Phi");
    fh_ams_theta_phi = R3B::root_owned<TH2F>("Ams_theta_vs_phi", "AMS theta vs phi", 90, 0, 90, 180, -180, 180);
    SetAxes(fh_ams_theta_phi, "Theta (degrees)", "Phi (degrees)", 1.2);
    fh_ams_theta_phi->GetXaxis()->SetTitleOffset(1.2);
    fh_ams_theta_phi->Draw("COLZ");

    cHitone = CreateCanvas("AMS_theta_top_bottom", "theta between opposite detectors", 1, 2);
    fh_ams_thetatop_thetabottom =
        R3B::root_owned<TH2F>("Ams_theta_top_vs_theta_bottom", "AMS theta top vs theta bottom", 90, 0, 90, 90, 0, 90);
    SetAxes(fh_ams_thetatop_thetabottom, "Theta top (degrees)", "Theta bottom (degrees)", 1.2);
    fh_ams_thetatop_thetabottom->GetXaxis()->SetTitleOffset(1.2);
    cHitone->cd(1);
    fh_ams_thetatop_thetabottom->Draw("COLZ");

    fh_Ams_openangle1 =
        R3B::root_owned<TH1F>("fh_Ams_opening_angle1", "AMS Opening Angle (beam hits target at (0,0,0))", 140, 0, 140);
    SetAxes(fh_Ams_openangle1, "Opening angle [degrees]", "Counts", 1.2);
    fh_Ams_openangle1->GetXaxis()->SetTitleOffset(1.2);
    cHitone->cd(2);
    fh_Ams_openangle1->Draw();

    cHittwo = CreateCanvas("AMS_theta_left_right", "theta between opposite detectors", 1, 2);
    fh_ams_thetaright_thetaleft =
        R3B::root_owned<TH2F>("Ams_theta_left_vs_theta_right", "AMS theta left vs theta right", 90, 0, 90, 90, 0, 90);
    SetAxes(fh_ams_thetaright_thetaleft, "Theta left (degrees)", "Theta right (degrees)", 1.2);
    fh_ams_thetaright_thetaleft->GetXaxis()->SetTitleOffset(1.2);
    cHittwo->cd(1);
    fh_ams_thetaright_thetaleft->Draw("COLZ");

    fh_Ams_openangle2 =
        R3B::root_owned<TH1F>("fh_Ams_opening_angle2", "AMS Opening Angle (beam hits target at (0,0,0))", 140, 0, 140);
    SetAxes(fh_Ams_openangle2, "Opening angle [degrees]", "Counts", 1.2);
    fh_Ams_openangle2->GetXaxis()->SetTitleOffset(1.2);
    cHittwo->cd(2);
    fh_Ams_openangle2->Draw();

    cHitPhis = CreateCanvas("AMS_Phi_Angles", "Phi between opposite detectors");
    fh_ams_phis =
        R3B::root_owned<TH2F>("Ams_phis", "AMS Phi angles between opposite detectors", 90, 0, 360, 90, 0, 360);
    SetAxes(fh_ams_phis, "Phi1 (degrees)", "Phi2 (degrees)", 1.2);
    fh_ams_phis->GetXaxis()->SetTitleOffset(1.2);
    fh_ams_phis->Draw("COLZ");

    cMap1 = CreateCanvas("AMS_top_right_Petal_1", "Correlation AMS_top_right and Califa Petals 1");
    fh_Califa_coinc_petal1 = R3B::root_owned<TH2F>(
        "Ams_top_right_vs_petal_1", "Correlation AMS_top_right and Califa Petal 1", 90, 0, 90, 30, 0, 90);
    SetAxes(fh_Califa_coinc_petal1, "Theta AMS (degrees)", "Theta petal 1 (degrees)", 1.2);
    fh_Califa_coinc_petal1->Draw("COLZ");

    cMap1e = CreateCanvas("AMS_top_right_Petal_1_E", "Correlation AMS_top_right and Califa Petals 1");
    fh_Califa_coinc_petal1e = R3B::root_owned<TH2F>(
        "Ams_top_right_vs_petal_1_E", "Correlation AMS_top_right and Califa Petal 1", 1000, 0, 5000, 250, 0, 600);
    SetAxes(fh_Califa_coinc_petal1e, "Energy AMS (arb. units)", "Energy petal 1 (MeV)", 1.3);
    fh_Califa_coinc_petal1e->Draw("COLZ");

    cMap2 = CreateCanvas("AMS_left_bottom_Petal_3_4", "Correlation AMS_left_bottom and Califa Petals 3 and 4");
    fh_Califa_coinc_petal2 = R3B::root_owned<TH2F>("Ams_left_bottom_vs_petal_3and4",
                                                   "Correlation AMS_left_bottom and Califa Petals 3 and 4",
                                                   90,
                                                   0,
                                                   90,
                                                   30,
                                                   0,
                                                   90);
    SetAxes(fh_Califa_coinc_petal2, "Theta AMS (degrees)", "Theta petal 3 and 4 (degrees)", 1.2);
    fh_Califa_coinc_petal2->Draw("COLZ");

    cMap2e = CreateCanvas("AMS_left_bottom_Petal_3_4_E", "Correlation AMS_left_bottom and Califa Petals 3 and 4");
    fh_Califa_coinc_petal2e = R3B::root_owned<TH2F>("Ams_left_bottom_vs_petal_3and4_E",
                                                    "Correlation AMS_left_bottom and Califa Petals 3 and 4",
                                                    1000,
                                                    0,
                                                    5000,
                                                    250,
                                                    0,
                                                    600);
    SetAxes(fh_Califa_coinc_petal2e, "Energy AMS (arb. units)", "Energy petal 3 and 4 (MeV)", 1.3);
    fh_Califa_coinc_petal2e->Draw("COLZ");

    cLos = CreateCanvas("Los", "LOS", 1, 2, 750, 850);
    fh_los_pos_MCFD =
        R3B::root_owned<TH2F>("los_pos_MCFD", "LOS MCFD Position emp. cal.", 1000, -10., 10., 1000, -10., 10.);
    fh_los_pos_TAMEX =
        R3B::root_owned<TH2F>("los_pos_TAMEX", "LOS TAMEX Position emp. cal.", 1000, -10., 10., 1000, -10., 10.);
    Int_t pad = 1;
    for (auto* hist : { fh_los_pos_MCFD, fh_los_pos_TAMEX })
    {
        hist->GetXaxis()->SetTitle("X position / cm");
        hist->GetYaxis()->SetTitle("Y position / cm");
        cLos->cd(pad++)->SetLogz();
        hist->Draw("colz");
    }

    fHistos = { fh_Califa_coinc_petal1,
                fh_Califa_coinc_petal2,
                fh_Califa_coinc_petal1e,
                fh_Califa_coinc_petal2e,
                fh_ams_theta_phi,
                fh_ams_thetatop_thetabottom,
                fh_ams_thetaright_thetaleft,
                fh_ams_phis,
                fh_Ams_openangle1,
                fh_Ams_openangle2,
                fh_los_pos_MCFD,
                fh_los_pos_TAMEX };
}

void R3BAmsCalifaCorrelatedOnlineSpectra::Reset_AMS_CALIFA_Histo()
{
    R3BLOG(info, "");
    for (auto* hist : fHistos)
    {
        hist->Reset();
    }
}

TVector3 R3BAmsCalifaCorrelatedOnlineSpectra::FillLosHistos()
{
    TVector3 posBeam(0., 0., 0.);
    const auto nHits = fCalItemsLos->GetEntriesFast();
    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* calData = dynamic_cast<const R3BLosCalData*>(fCalItemsLos->At(i));
        if (!calData)
        {
            continue;
        }

        if (calData->GetDetector() != 1)
        {
            R3BLOG(warn, "Wrong detector ID for LOS!");
            continue;
        }

        LosTimes vftx{};
        LosTimes leading{};
        LosTimes trailing{};
        for (Int_t pmt = 0; pmt < NbPmts; pmt++)
        {
            vftx[pmt] = calData->GetTimeV_ns(pmt);
            leading[pmt] = calData->GetTimeL_ns(pmt);
            trailing[pmt] = calData->GetTimeT_ns(pmt);
        }

        // Position from VFTX, with an empirical calibration (to be properly done)
        if (IsComplete(vftx))
        {
            fh_los_pos_MCFD->Fill(GetLosX(vftx) * 3., GetLosY(vftx) * 3.);
        }

        // Position from tamex, the calibration has to be properly done
        if (IsComplete(leading) && IsComplete(trailing))
        {
            // FIXME: this position is not calibrated (offsets and effective velocities), it has the opposite sign to
            // the one given by R3BLosTCal2Hit and it is in cm, while the positions of the AMS hits are in mm
            posBeam.SetXYZ(GetLosX(leading), GetLosY(leading), 0.);
            fh_los_pos_TAMEX->Fill(posBeam.X(), posBeam.Y());
        }
    }
    return posBeam;
}

void R3BAmsCalifaCorrelatedOnlineSpectra::Exec(Option_t* /*option*/)
{
    // los
    const auto posBeam = HasData(fCalItemsLos) ? FillLosHistos() : TVector3(0., 0., 0.);

    // ams
    constexpr Double_t MinEnergyAms = 80.;
    constexpr Double_t MaxEnergyAms = 8500.;
    std::vector<std::vector<TVector3>> hitsAms(std::max(fNbDet, 4)); // position of the hits in each detector
    std::vector<AngleEnergy> hitsTopRight;                           // detectors 0 and 1
    std::vector<AngleEnergy> hitsBottomLeft;                         // detectors 2 and 3
    for (Int_t ihit = 0; HasData(fHitItemsAms) && ihit < fHitItemsAms->GetEntriesFast(); ihit++)
    {
        const auto* hit = dynamic_cast<const R3BAmsHitData*>(fHitItemsAms->At(ihit));
        if (!hit || hit->GetEnergyS() < MinEnergyAms || hit->GetEnergyK() < MinEnergyAms ||
            hit->GetEnergyS() > MaxEnergyAms || hit->GetEnergyK() > MaxEnergyAms)
        {
            continue;
        }

        const auto det = hit->GetDetId();
        if (!R3B::Ams::IsInRange(det, fNbDet))
        {
            R3BLOG(warn, "Detector id is " << det << ", but there are only " << fNbDet << " detectors");
            continue;
        }

        const auto position = hit->GetPosLab() - posBeam;
        const auto theta = ToDegrees(position.Theta());
        hitsAms[det].push_back(position);
        fh_ams_theta_phi->Fill(theta, ToDegrees(position.Phi()));

        auto& hits = (det == 2 || det == 3) ? hitsBottomLeft : hitsTopRight;
        hits.push_back({ theta, hit->GetEnergyS() + hit->GetEnergyK() });
    }

    // CALIFA
    std::vector<AngleEnergy> hitsPetal1;
    std::vector<AngleEnergy> hitsPetal34;
    for (Int_t ihit = 0; HasData(fHitItemsCalifa) && ihit < fHitItemsCalifa->GetEntriesFast(); ihit++)
    {
        const auto* hit = dynamic_cast<const R3BCalifaClusterData*>(fHitItemsCalifa->At(ihit));
        if (!hit)
        {
            continue;
        }

        const auto theta = ToDegrees(hit->GetTheta());
        const auto phi = ToDegrees(hit->GetPhi());
        const AngleEnergy cluster{ theta, hit->GetEnergy() / 1000. };
        if (phi > 120 && theta > 10)
        {
            hitsPetal1.push_back(cluster);
        }
        else if (phi > -100 && phi < -10 && theta > 10)
        {
            hitsPetal34.push_back(cluster);
        }
    }

    // comparison between AMS and Califa clusters
    FillCoincidences(hitsTopRight, hitsPetal1, fh_Califa_coinc_petal1, fh_Califa_coinc_petal1e);
    FillCoincidences(hitsBottomLeft, hitsPetal34, fh_Califa_coinc_petal2, fh_Califa_coinc_petal2e);

    // AMS, all the pairs of detectors: 0 top, 1 right, 2 bottom and 3 left
    for (Int_t det1 = 0; det1 < 3; det1++)
    {
        for (Int_t det2 = det1 + 1; det2 < 4; det2++)
        {
            const bool isTopBottom = det1 == 0 && det2 == 2;
            const bool isRightLeft = det1 == 1 && det2 == 3;
            for (size_t i = 0; i < hitsAms[det1].size(); i++)
            {
                for (size_t j = 0; j < hitsAms[det2].size(); j++)
                {
                    const auto& hit1 = hitsAms[det1][i];
                    const auto& hit2 = hitsAms[det2][j];
                    if (isTopBottom || isRightLeft)
                    {
                        const auto thetaopen = ToDegrees(hit1.Angle(hit2));
                        if (!(thetaopen > 0))
                        {
                            R3BLOG(warn, "Problem with opening angles");
                            continue;
                        }
                        (isTopBottom ? fh_ams_thetatop_thetabottom : fh_ams_thetaright_thetaleft)
                            ->Fill(ToDegrees(hit1.Theta()), ToDegrees(hit2.Theta()));
                        (isTopBottom ? fh_Ams_openangle1 : fh_Ams_openangle2)->Fill(thetaopen);
                    }
                    FillPhis(hit1, hit2);
                }
            }
        }
    }

    fNEvents += 1;
}

void R3BAmsCalifaCorrelatedOnlineSpectra::FillCoincidences(const std::vector<AngleEnergy>& amsHits,
                                                           const std::vector<AngleEnergy>& califaHits,
                                                           TH2F* angles,
                                                           TH2F* energies)
{
    constexpr Double_t Window = 14.3; // degrees
    for (const auto& ams : amsHits)
    {
        for (const auto& califa : califaHits)
        {
            if (std::abs(califa.theta - ams.theta) < Window && califa.theta > 10.)
            {
                angles->Fill(ams.theta, califa.theta);
                energies->Fill(ams.energy, califa.energy);
            }
        }
    }
}

void R3BAmsCalifaCorrelatedOnlineSpectra::FillPhis(const TVector3& hit1, const TVector3& hit2)
{
    // The order is random to have a symmetric histogram
    auto phi1 = GetPhi360(hit1);
    auto phi2 = GetPhi360(hit2);
    if (gRandom->Uniform(0., 1.) <= 0.5)
    {
        std::swap(phi1, phi2);
    }
    fh_ams_phis->Fill(phi1, phi2);
}

void R3BAmsCalifaCorrelatedOnlineSpectra::FinishEvent()
{
    for (auto* items : { fHitItemsAms, fHitItemsCalifa, fCalItemsLos })
    {
        if (items)
        {
            items->Clear();
        }
    }
}

void R3BAmsCalifaCorrelatedOnlineSpectra::FinishTask()
{
    if (fHitItemsAms)
    {
        cAMSangles->Write();
        cHitone->Write();
        cHittwo->Write();
        cHitPhis->Write();
    }
    if (fHitItemsAms && fHitItemsCalifa)
    {
        cMap1->Write();
        cMap2->Write();
        cMap1e->Write();
        cMap2e->Write();
    }
}

ClassImp(R3BAmsCalifaCorrelatedOnlineSpectra)
