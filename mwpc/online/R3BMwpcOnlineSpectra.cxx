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
// -----                  R3BMwpcOnlineSpectra            -----
// -----    Created 29/09/19 by J.L. Rodriguez-Sanchez    -----
// -----           Fill MWPC online histograms            -----
// ------------------------------------------------------------

/*
 * This task should fill histograms with MWPC online data
 */

#include "R3BMwpcOnlineSpectra.h"
#include "R3BEventHeader.h"
#include "R3BLogger.h"
#include "R3BMwpcCalData.h"
#include "R3BMwpcHitData.h"
#include "R3BMwpcMappedData.h"
#include "R3BMwpcOnlineUtils.h"
#include "R3BShared.h"

#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRunOnline.h>

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TFolder.h>
#include <TH1F.h>
#include <TH1I.h>
#include <TH2F.h>
#include <TH2I.h>
#include <THttpServer.h>
#include <TRandom.h>

using namespace R3B::Mwpc;

namespace
{
    struct Binning
    {
        int bins;
        double min;
        double max;
    };

    // Binning of the histograms that depend on the detector
    struct Layout
    {
        std::vector<int> planes;
        Binning mapPadsX; // number of pads per event
        Binning mapPadsY;
        Binning mapX; // pads at MAPPED level
        Binning mapY;
        Binning calX; // pads at CAL level
        Binning calY;
        Binning cal2DX;
        Binning hitX; // positions in mm
        Binning hitY;
    };

    Layout GetLayout(const TString& det)
    {
        constexpr Binning pads64{ 64, 0.5, 64.5 };
        constexpr Binning pads40{ 40, 0.5, 40.5 };
        constexpr Binning map64{ 67, -1.5, 65.5 };
        constexpr Binning map40{ 43, -1.5, 41.5 };
        constexpr Binning hit200{ 400, -100., 100. };

        if (det == "Mwpc0")
        {
            return { { PlaneX, PlaneY }, map64, map64, map64, map64, pads64, pads64, pads64, hit200, hit200 };
        }
        if (det == "Mwpc1" || det == "Mwpc2")
        {
            return { { PlaneX, PlaneXup, PlaneY }, map64, map40, map64, map40, pads64, pads40, pads64, hit200, hit200 };
        }
        return { { PlaneX, PlaneY },    { 243, -1.5, 241.5 }, { 403, -1.5, 401.5 }, { 402, -1.5, 400.5 },
                 { 152, -1.5, 150.5 },  { 400, 0.5, 400.5 },  { 120, 0.5, 120.5 },  { 288, 0.5, 288.5 },
                 { 1800, -450., 450. }, { 1200, -300., 300. } };
    }

    template <typename Hist>
    Hist* CreateHist(const TString& name, const TString& title, const Binning& x)
    {
        return R3B::root_owned<Hist>(name, title, x.bins, x.min, x.max);
    }

    template <typename Hist>
    Hist* CreateHist(const TString& name, const TString& title, const Binning& x, const Binning& y)
    {
        return R3B::root_owned<Hist>(name, title, x.bins, x.min, x.max, y.bins, y.min, y.max);
    }
} // namespace

R3BMwpcOnlineSpectra::R3BMwpcOnlineSpectra()
    : R3BMwpcOnlineSpectra("R3BMwpcOnlineSpectra", 1, "Mwpc0")
{
}

R3BMwpcOnlineSpectra::R3BMwpcOnlineSpectra(const TString& name, Int_t iVerbose, const TString& namedet)
    : FairTask(name, iVerbose)
    , fNameDet(namedet)
{
}

InitStatus R3BMwpcOnlineSpectra::Init()
{
    R3BLOG(info, "for " << fNameDet);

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

    // try to get a handle on the EventHeader. EventHeader may not be
    // present though and hence may be null. Take care when using.
    fHeader = dynamic_cast<R3BEventHeader*>(mgr->GetObject("EventHeader."));
    R3BLOG_IF(warn, !fHeader, "EventHeader. not found");
    R3BLOG_IF(info, fHeader, "EventHeader. found");

    // get access to mapped data of mwpcs
    fMapItemsMwpc = dynamic_cast<TClonesArray*>(mgr->GetObject(fNameDet + "MappedData"));
    R3BLOG_IF(fatal, !fMapItemsMwpc, fNameDet + "MappedData not found");

    // get access to cal data of mwpcs
    fCalItemsMwpc = dynamic_cast<TClonesArray*>(mgr->GetObject(fNameDet + "CalData"));
    R3BLOG_IF(fatal, !fCalItemsMwpc, fNameDet + "CalData not found");

    // get access to hit data of mwpcs
    fHitItemsMwpc = dynamic_cast<TClonesArray*>(mgr->GetObject(fNameDet + "HitData"));
    R3BLOG_IF(warn, !fHitItemsMwpc, fNameDet + "HitData not found");

    // Create histograms for detectors
    CreateMappedHistos();
    CreateCalHistos();
    CreateHitHistos();

    // MAIN FOLDER-MWPC
    auto* mainfolMW = new TFolder(fNameDet, fNameDet + " info"); // NOLINT, owned by FairRunOnline
    const auto addCanvases = [mainfolMW](const std::vector<TCanvas*>& canvases)
    {
        for (auto* canvas : canvases)
        {
            mainfolMW->Add(canvas);
        }
    };
    addCanvases(fMapCanvas);
    addCanvases(fCalCanvas);
    if (fHitItemsMwpc)
    {
        addCanvases(fHitCanvas);
    }
    run->AddObject(mainfolMW);

    // Register command to reset histograms
    run->GetHttpServer()->RegisterCommand("Reset_" + fNameDet + "_HIST",
                                          TString::Format("/Objects/%s/->Reset_Histo()", GetName()));

    return kSUCCESS;
}

// -----   Histograms at MAPPED level   -----------------------------------------
void R3BMwpcOnlineSpectra::CreateMappedHistos()
{
    const auto layout = GetLayout(fNameDet);
    const auto nbPlanes = static_cast<int>(layout.planes.size());
    auto* cPads = CreateCanvas(fNameDet + "_nPads", fNameDet + "_nPads", nbPlanes, 1);
    auto* cCharge = CreateCanvas(fNameDet + "_Q", fNameDet + "_Q", nbPlanes, 1);
    fMapCanvas = { cPads, cCharge };

    const std::array<int, 3> colors{ kBlue + 3, kBlue - 3, kRed + 3 };
    int pad = 0;
    for (const auto plane : layout.planes)
    {
        ++pad;
        const bool isY = plane == PlaneY;
        const auto prefix = fNameDet + TString::Format("_Plane%d", plane);

        auto& hPads = fh1_mwpc_map_nPads.at(plane - 1);
        hPads = CreateHist<TH1I>(
            prefix + "_nPadsPerEvent", prefix + "_nPadsPerEvent", isY ? layout.mapPadsY : layout.mapPadsX);
        hPads->SetFillColor(static_cast<Color_t>(colors.at(plane - 1)));
        DrawHist(cPads, pad, hPads);

        auto& hCharge = fh2_mwpc_map_q.at(plane - 1);
        hCharge = CreateHist<TH2I>(prefix + "Q", prefix + "Q", isY ? layout.mapY : layout.mapX, { 1000, 0, 5000 });
        hCharge->GetXaxis()->SetTitle(isY ? "Y Pad number" : "X Pad number");
        hCharge->GetYaxis()->SetTitle("Charge [channels]");
        DrawHist(cCharge, pad, hCharge);

        fHistos.push_back(hPads);
        fHistos.push_back(hCharge);
    }
}

// -----   Histograms at CAL level   --------------------------------------------
void R3BMwpcOnlineSpectra::CreateCalHistos()
{
    const auto layout = GetLayout(fNameDet);
    constexpr Binning charge{ 4200, 0, 4200 };

    auto* cCal = CreateCanvas(fNameDet + "_cal", fNameDet + " cal info", 2, 1);
    auto* cCal2D = CreateCanvas(fNameDet + "_cal2D", fNameDet + " cal 2D info");
    auto* cChargeX = CreateCanvas(fNameDet + "_XQ", "");
    auto* cChargeY = CreateCanvas(fNameDet + "_YQ", "");
    fCalCanvas = { cCal, cCal2D, cChargeX, cChargeY };

    fh1_mwpc_calx = CreateHist<TH1F>("fh1_" + fNameDet + "_posx_cal", fNameDet + ": Position X", layout.calX);
    SetStyle(fh1_mwpc_calx, "Position X [pads]", "Counts", 1.15);

    fh1_mwpc_caly = CreateHist<TH1F>("fh1_" + fNameDet + "_posy_cal", fNameDet + ": Position Y", layout.calY);
    SetStyle(fh1_mwpc_caly, "Position Y [pads]", "Counts", 1.15);

    for (auto* hist : { fh1_mwpc_calx, fh1_mwpc_caly })
    {
        hist->SetFillColor(8);
        hist->SetLineColor(1);
    }

    fh2_mwpc_cal =
        CreateHist<TH2F>("fh2_" + fNameDet + "_posXy_cal", fNameDet + ": Position X vs Y", layout.cal2DX, layout.calY);
    SetStyle(fh2_mwpc_cal, "Position X [pads]", "Position Y [pads]");

    fh2_mwpc_xq = CreateHist<TH2F>("fh2_" + fNameDet + "_XQ", fNameDet + ": Pad vs XQ", layout.calX, charge);
    SetStyle(fh2_mwpc_xq, "Pad number", "Charge [channels]");

    fh2_mwpc_yq = CreateHist<TH2F>("fh2_" + fNameDet + "_YQ", fNameDet + ": Pad vs YQ", layout.calY, charge);
    SetStyle(fh2_mwpc_yq, "Pad number", "Charge [channels]");

    DrawHist(cCal, 1, fh1_mwpc_calx);
    DrawHist(cCal, 2, fh1_mwpc_caly);
    DrawHist(cCal2D, 0, fh2_mwpc_cal);
    DrawHist(cChargeX, 0, fh2_mwpc_xq);
    DrawHist(cChargeY, 0, fh2_mwpc_yq);
    fHistos.insert(fHistos.end(), { fh1_mwpc_calx, fh1_mwpc_caly, fh2_mwpc_cal, fh2_mwpc_xq, fh2_mwpc_yq });
}

// -----   Histograms at HIT level   --------------------------------------------
void R3BMwpcOnlineSpectra::CreateHitHistos()
{
    const auto layout = GetLayout(fNameDet);
    const TString xTitle = "(Wixhausen)<---  X (mm)  ---> (Messel)";

    auto* cX = CreateCanvas(fNameDet + "_Xpos", "");
    auto* cY = CreateCanvas(fNameDet + "_Ypos", "");
    auto* cXY = CreateCanvas(fNameDet + "_XYpos", "");
    fHitCanvas = { cX, cY, cXY };

    fh1_Xpos = CreateHist<TH1F>("fh1_" + fNameDet + "_Xpos", fNameDet + ": X (mm)", layout.hitX);
    SetStyle(fh1_Xpos, xTitle, "counts per bin");

    fh1_Ypos = CreateHist<TH1F>("fh1_" + fNameDet + "_Ypos", fNameDet + ": Y (mm)", layout.hitY);
    SetStyle(fh1_Ypos, "Y (mm)", "counts per bin");

    for (auto* hist : { fh1_Xpos, fh1_Ypos })
    {
        hist->SetFillColor(8);
        hist->SetLineColor(1);
    }

    fh2_XYpos = CreateHist<TH2F>("fh2_" + fNameDet + "_XYpos", fNameDet + ": Y vs X (mm)", layout.hitX, layout.hitY);
    SetStyle(fh2_XYpos, xTitle, "Y (mm)");

    DrawHist(cX, 0, fh1_Xpos);
    DrawHist(cY, 0, fh1_Ypos);
    DrawHist(cXY, 0, fh2_XYpos);
    fHistos.insert(fHistos.end(), { fh1_Xpos, fh1_Ypos, fh2_XYpos });
}

void R3BMwpcOnlineSpectra::Reset_Histo()
{
    R3BLOG(info, "for " << fNameDet);
    for (auto* hist : fHistos)
    {
        hist->Reset();
    }
}

bool R3BMwpcOnlineSpectra::IsGoodEvent() const
{
    if (!fHeader)
    {
        return true;
    }

    // Check for requested trigger (Todo: should be done globally / somewhere else)
    if (fTrigger >= 0 && fHeader->GetTrigger() != fTrigger)
    {
        return false;
    }

    // All the tpat bits of the event have to be in the range [fTpat1, fTpat2]
    if (fTpat1 >= 0 && fTpat2 >= 0)
    {
        for (int bit = 0; bit < 16; bit++)
        {
            const int tpat = bit + 1; // tpat = 1-16; bit = 0-15
            const bool isOn = (fHeader->GetTpat() & (1 << bit)) != 0;
            if (isOn && (tpat < fTpat1 || tpat > fTpat2))
            {
                return false;
            }
        }
    }
    return true;
}

void R3BMwpcOnlineSpectra::Exec(Option_t* /*option*/)
{
    if (!IsGoodEvent())
    {
        return;
    }

    // Fill Mapped data
    if (HasData(fMapItemsMwpc))
    {
        std::array<Int_t, 3> nPadsPerEvent{};
        for (Int_t ihit = 0; ihit < fMapItemsMwpc->GetEntriesFast(); ihit++)
        {
            const auto* hit = dynamic_cast<const R3BMwpcMappedData*>(fMapItemsMwpc->At(ihit));
            const auto index = hit ? static_cast<int>(hit->GetPlane()) - 1 : -1;
            if (index < 0 || index >= static_cast<int>(fh2_mwpc_map_q.size()) || !fh2_mwpc_map_q[index])
            {
                continue;
            }
            nPadsPerEvent[index]++;
            fh2_mwpc_map_q[index]->Fill(hit->GetPad(), hit->GetQ());
        }
        for (size_t i = 0; i < nPadsPerEvent.size(); i++)
        {
            if (fh1_mwpc_map_nPads[i])
            {
                fh1_mwpc_map_nPads[i]->Fill(nPadsPerEvent[i]);
            }
        }
    }

    // Fill Cal data
    if (HasData(fCalItemsMwpc))
    {
        MaxPads maxPads;
        for (Int_t ihit = 0; ihit < fCalItemsMwpc->GetEntriesFast(); ihit++)
        {
            const auto* hit = dynamic_cast<const R3BMwpcCalData*>(fCalItemsMwpc->At(ihit));
            if (!hit)
            {
                continue;
            }
            maxPads.Add(*hit);
            if (hit->GetPlane() == PlaneX || hit->GetPlane() == PlaneXup)
            {
                fh1_mwpc_calx->Fill(hit->GetPad());
                fh2_mwpc_xq->Fill(hit->GetPad() + gRandom->Uniform(-0.5, 0.5), hit->GetQ());
            }
            else if (hit->GetPlane() == PlaneY)
            {
                fh1_mwpc_caly->Fill(hit->GetPad());
                fh2_mwpc_yq->Fill(hit->GetPad() + gRandom->Uniform(-0.5, 0.5), hit->GetQ());
            }
        }
        if (maxPads.GetX() > -1 && maxPads.GetY() > -1)
        {
            fh2_mwpc_cal->Fill(maxPads.GetX(), maxPads.GetY());
        }
    }

    // Fill Hit data
    if (HasData(fHitItemsMwpc))
    {
        for (Int_t ihit = 0; ihit < fHitItemsMwpc->GetEntriesFast(); ihit++)
        {
            if (const auto* hit = dynamic_cast<const R3BMwpcHitData*>(fHitItemsMwpc->At(ihit)))
            {
                fh1_Xpos->Fill(hit->GetX());
                fh1_Ypos->Fill(hit->GetY());
                fh2_XYpos->Fill(hit->GetX(), hit->GetY());
            }
        }
    }

    fNEvents++;
}

void R3BMwpcOnlineSpectra::FinishEvent()
{
    ClearData(fMapItemsMwpc);
    ClearData(fCalItemsMwpc);
    ClearData(fHitItemsMwpc);
}

void R3BMwpcOnlineSpectra::FinishTask()
{
    if (fMapItemsMwpc)
    {
        for (auto* canvas : fMapCanvas)
        {
            canvas->Write();
        }
    }
    if (fCalItemsMwpc)
    {
        fCalCanvas[0]->Write();
        fCalCanvas[1]->Write();
        fh2_mwpc_xq->Write();
        fh2_mwpc_yq->Write();
    }
    if (fHitItemsMwpc)
    {
        for (auto* canvas : fHitCanvas)
        {
            canvas->Write();
        }
    }
}

ClassImp(R3BMwpcOnlineSpectra)
