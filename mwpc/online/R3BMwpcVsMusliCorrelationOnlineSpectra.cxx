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

#include "R3BMwpcVsMusliCorrelationOnlineSpectra.h"
#include "R3BLogger.h"
#include "R3BMusliMappedData.h"
#include "R3BMwpcCalData.h"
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

#include <array>

using namespace R3B::Mwpc;

namespace
{
    // Signals of Musli at Mapped level
    constexpr UInt_t MusliA07A08 = 4; // pair of anodes A07/A08
    constexpr UInt_t MusliEmap16 = 15;
    constexpr UInt_t MusliTref = 17;

    // Charges of one plane and pad (1-based) with the maximum charge
    class PlaneCharge
    {
      public:
        void Add(const R3BMwpcCalData& hit)
        {
            const auto index = static_cast<int>(hit.GetPad()) - 1;
            if (index < 0 || index >= static_cast<int>(fCharges.size()))
            {
                return;
            }
            fCharges[index] += hit.GetQ();
            if (fCharges[index] > fMax)
            {
                fPad = index + 1;
                fMax = fCharges[index];
            }
        }

        [[nodiscard]] int GetPad() const { return fPad; }
        [[nodiscard]] UInt_t GetMax() const { return fMax; }

      private:
        std::array<UInt_t, 64> fCharges{};
        UInt_t fMax = 0;
        int fPad = -1;
    };
} // namespace

R3BMwpcVsMusliCorrelationOnlineSpectra::R3BMwpcVsMusliCorrelationOnlineSpectra()
    : R3BMwpcVsMusliCorrelationOnlineSpectra("MwpcVsMusliCorrelationOnlineSpectra", 1, "Mwpc2")
{
}

R3BMwpcVsMusliCorrelationOnlineSpectra::R3BMwpcVsMusliCorrelationOnlineSpectra(const TString& name,
                                                                               Int_t iVerbose,
                                                                               const TString& namedet)
    : FairTask(name, iVerbose)
    , fNameDet(namedet)
{
}

InitStatus R3BMwpcVsMusliCorrelationOnlineSpectra::Init()
{
    R3BLOG(info, fNameDet << " vs Musli");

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

    // get access to CAL data of the MWPC detector
    fCalItemsMwpc = dynamic_cast<TClonesArray*>(mgr->GetObject(fNameDet + "CalData"));
    R3BLOG_IF(info, !fCalItemsMwpc, fNameDet + "CalData not found");

    // get access to the MAPPED data of the MUSLI
    fMapItemsMusli = dynamic_cast<TClonesArray*>(mgr->GetObject("MusliMappedData"));
    R3BLOG_IF(info, !fMapItemsMusli, "No MusliMappedData found");

    // get access to the CAL data of the MUSLI
    fCalItemsMusli = dynamic_cast<TClonesArray*>(mgr->GetObject("MusliCalData"));
    R3BLOG_IF(info, !fCalItemsMusli, "No MusliCalData found");

    // MAIN FOLDER
    auto* mainfol = new TFolder(fNameDet + "VsMusli", fNameDet + "VsMusli info"); // NOLINT, owned by FairRunOnline
    if (fCalItemsMwpc && fMapItemsMusli)
    {
        // Create histograms for detectors
        CreateHistos();
        mainfol->Add(cPosX);
        mainfol->Add(cQvsPad);
    }
    run->AddObject(mainfol);

    // Register command to reset histograms
    run->GetHttpServer()->RegisterCommand("Reset_" + fNameDet + "_Musli_HIST",
                                          TString::Format("/Objects/%s/->Reset_Histo()", GetName()));

    return kSUCCESS;
}

void R3BMwpcVsMusliCorrelationOnlineSpectra::CreateHistos()
{
    // Pad with the maximum charge vs drift time in Musli
    cPosX = CreateCanvas(fNameDet + "PadX", fNameDet + " vs Musli DTraw info", 2, 1);
    const auto createPosX = [this](int pad, const TString& name, const TString& title, const TString& plane)
    {
        auto* hist =
            R3B::root_owned<TH2F>("fh2_" + fNameDet + "_cal" + name + "_Musli_DTraw_A7_A8",
                                  "Position-" + title + ": " + fNameDet + " vs Musli DTraw for the pair A07/A08",
                                  2000,
                                  -5000,
                                  35000,
                                  64,
                                  0.5,
                                  64.5);
        SetStyle(hist, "Musli A07/A08 - DTraw [100ps]", fNameDet + plane + " [pads]");
        DrawHist(cPosX, pad, hist);
        fHistos.push_back(hist);
        return hist;
    };
    fh2_map_padxdown = createPosX(1, "xdown", "Xdown [plane1]", "-Xdown");
    fh2_map_padxup = createPosX(2, "xup", "Xup [plane2]", "-Xup");

    // Maximum charge vs pad
    cQvsPad = CreateCanvas(fNameDet + "QvsPad", fNameDet + " QvsPad if Musli Emap16 info", 3, 1);
    const auto createCharge = [this](int pad, const TString& plane, const TString& title)
    {
        auto* hist = R3B::root_owned<TH2F>("fh2_" + fNameDet + "_" + plane + "_QvsPad_ifEmap16",
                                           "Qmax vs Pad" + title + ": " + fNameDet + " if Musli Emap16",
                                           64,
                                           0.5,
                                           64.5,
                                           1025,
                                           0,
                                           4100);
        SetStyle(hist, fNameDet + "-" + plane + " [pads]", "Qmax [channels]");
        DrawHist(cQvsPad, pad, hist);
        fHistos.push_back(hist);
        return hist;
    };
    fh2_map_QmaxVsPadXdown = createCharge(1, "Xdown", "Xdown [plane1]");
    fh2_map_QmaxVsPadXup = createCharge(2, "Xup", "Xup [plane2]");
    fh2_map_QmaxVsPadY = createCharge(3, "Y", "Y [plane3]");
}

void R3BMwpcVsMusliCorrelationOnlineSpectra::Reset_Histo()
{
    R3BLOG(info, fNameDet << " vs Musli");
    for (auto* hist : fHistos)
    {
        hist->Reset();
    }
}

void R3BMwpcVsMusliCorrelationOnlineSpectra::Exec(Option_t* /*option*/)
{
    if (HasData(fCalItemsMwpc) && HasData(fMapItemsMusli))
    {
        // Read Mwpc - Cal data
        PlaneCharge xdown;
        PlaneCharge xup;
        PlaneCharge y;
        for (Int_t ihit = 0; ihit < fCalItemsMwpc->GetEntriesFast(); ihit++)
        {
            const auto* hit = dynamic_cast<const R3BMwpcCalData*>(fCalItemsMwpc->At(ihit));
            if (!hit)
            {
                continue;
            }
            if (hit->GetPlane() == PlaneX)
            {
                xdown.Add(*hit);
            }
            else if (hit->GetPlane() == PlaneXup)
            {
                xup.Add(*hit);
            }
            else if (hit->GetPlane() == PlaneY)
            {
                y.Add(*hit);
            }
        }

        // Read Musli = Mapped data
        const auto nHits = fMapItemsMusli->GetEntriesFast();
        UInt_t tref = 0; // Time of the Tref CFD signal
        for (Int_t ihit = 0; ihit < nHits; ihit++)
        {
            const auto* hit = dynamic_cast<const R3BMusliMappedData*>(fMapItemsMusli->At(ihit));
            if (hit && hit->GetSignal() == MusliTref)
            {
                tref = hit->GetTime();
            }
        }

        for (Int_t ihit = 0; tref > 0 && ihit < nHits; ihit++)
        {
            const auto* hit = dynamic_cast<const R3BMusliMappedData*>(fMapItemsMusli->At(ihit));
            if (!hit)
            {
                continue;
            }
            if (hit->GetSignal() == MusliEmap16) // if we have something in Emap16
            {
                fh2_map_QmaxVsPadXdown->Fill(xdown.GetPad(), xdown.GetMax());
                fh2_map_QmaxVsPadXup->Fill(xup.GetPad(), xup.GetMax());
                fh2_map_QmaxVsPadY->Fill(y.GetPad(), y.GetMax());
            }
            else if (hit->GetSignal() == MusliA07A08)
            {
                // NOTE: difference of unsigned integers, the negative values go to the overflow bin
                fh2_map_padxdown->Fill(hit->GetTime() - tref, xdown.GetPad());
                fh2_map_padxup->Fill(hit->GetTime() - tref, xup.GetPad());
            }
        }
    }

    fNEvents += 1;
}

void R3BMwpcVsMusliCorrelationOnlineSpectra::FinishEvent()
{
    ClearData(fCalItemsMwpc);
    ClearData(fMapItemsMusli);
    ClearData(fCalItemsMusli);
}

void R3BMwpcVsMusliCorrelationOnlineSpectra::FinishTask()
{
    if (cQvsPad && cPosX)
    {
        cQvsPad->Write();
        cPosX->Write();
    }
}

ClassImp(R3BMwpcVsMusliCorrelationOnlineSpectra)
