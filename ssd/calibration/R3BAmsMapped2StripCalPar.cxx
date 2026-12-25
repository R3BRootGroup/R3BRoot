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

// -------------------------------------------------------------------------
// -----         R3BAmsMapped2StripCalPar source file                  -----
// -----             Created 29/05/18  by J.L. Rodriguez-Sanchez       -----
// -------------------------------------------------------------------------

// R3B headers
#include "R3BAmsMapped2StripCalPar.h"
#include "R3BAmsLayout.h"
#include "R3BAmsMappedData.h"
#include "R3BAmsMappingPar.h"
#include "R3BAmsStripCalPar.h"
#include "R3BLogger.h"
#include "R3BShared.h"

// Fair headers
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// ROOT headers
#include <TCanvas.h>
#include <TClonesArray.h>
#include <TF1.h>
#include <TGraph.h>
#include <TH1F.h>

#include <algorithm>
#include <fstream>

namespace
{
    constexpr Int_t NbParams = 3; // Gaussian function: constant, mean and sigma
} // namespace

// R3BAmsMapped2StripCalPar: Default Constructor --------------------------
R3BAmsMapped2StripCalPar::R3BAmsMapped2StripCalPar()
    : R3BAmsMapped2StripCalPar("R3B AMS Pedestal Finder", 1)
{
}

// R3BAmsMapped2StripCalPar: Standard Constructor --------------------------
R3BAmsMapped2StripCalPar::R3BAmsMapped2StripCalPar(const TString& name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

void R3BAmsMapped2StripCalPar::SetParContainers()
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

void R3BAmsMapped2StripCalPar::SetParameter()
{
    //--- Parameter Container ---
    fNumDets = fMap_Par->GetNumDets(); // Number of ams detectors
    R3BLOG(info, "Nb of detectors: " << fNumDets);
    fMap_Par->printParams();
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BAmsMapped2StripCalPar::Init()
{
    R3BLOG(info, "");

    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(error, "FairRootManager not found");
        return kFATAL;
    }

    fAmsMappedDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("AmsMappedData"));
    if (!fAmsMappedDataCA)
    {
        R3BLOG(error, "AmsMappedData not found");
        return kFATAL;
    }

    auto* rtdb = FairRuntimeDb::instance();
    if (!rtdb)
    {
        R3BLOG(error, "FairRuntimeDb not found");
        return kFATAL;
    }

    fStrip_Par = dynamic_cast<R3BAmsStripCalPar*>(rtdb->getContainer("amsStripCalPar"));
    if (!fStrip_Par)
    {
        R3BLOG(error, "Couldn't get handle on amsStripCalPar container");
        return kFATAL;
    }

    if (!fMap_Par)
    {
        R3BLOG(error, "amsMappingPar container not found");
        return kFATAL;
    }

    // Set container with mapping parameters
    SetParameter();

    for (Int_t i = 0; i < fNumStrips * fNumDets; i++)
    {
        const auto name = TString::Format("fh_Map_energy_strip_%i", i + 1);
        fh_Map_energy_strip.push_back(
            R3B::root_owned<TH1F>(name, name, fMapHistos_bins, fMapHistos_left, fMapHistos_right));
    }

    return kSUCCESS;
}

// -----   Public method ReInit   --------------------------------------------
InitStatus R3BAmsMapped2StripCalPar::ReInit()
{
    SetParContainers();
    return kSUCCESS;
}

// -----   Public method Exec   --------------------------------------------
void R3BAmsMapped2StripCalPar::Exec(Option_t* /*option*/)
{
    for (Int_t i = 0; i < fAmsMappedDataCA->GetEntriesFast(); i++)
    {
        const auto* hit = dynamic_cast<const R3BAmsMappedData*>(fAmsMappedDataCA->At(i));
        if (!hit)
        {
            continue;
        }

        const auto det = hit->GetDetectorId();
        const auto strip = hit->GetStripId();
        if (!R3B::Ams::IsInRange(det, fNumDets) || !R3B::Ams::IsInRange(strip, fNumStrips))
        {
            R3BLOG(warn, "Strip " << strip << " of the detector " << det << " is not in the parameters");
            continue;
        }
        fh_Map_energy_strip[strip + fNumStrips * det]->Fill(hit->GetEnergy());
    }
}

// ---- Public method Finish   --------------------------------------------------
void R3BAmsMapped2StripCalPar::FinishTask()
{
    SearchPedestals();
    if (fPrint)
    {
        PrintParamsDaq();
    }
}

//------------------
void R3BAmsMapped2StripCalPar::PrintParamsDaq()
{
    R3BLOG(info, "Printing parameters for DAQ");

    constexpr Double_t cn_limit = 15.;
    constexpr Double_t threshold1 = 4.0;
    constexpr Double_t threshold2 = 2.;
    constexpr Int_t StripsPerLine = 16;

    // The values are written in hexadecimal and in units of 1/8 channels
    const auto writeFile = [&](const char* name, auto getValue)
    {
        std::ofstream file(name);
        R3BLOG_IF(error, !file, "Could not open the file " << name);
        for (Int_t d = 0; d < fNumDets; d++)
        {
            // sam+gtb+siderem+20000
            const auto detID =
                fMap_Par->GetSam(d + 1) * 1000 + fMap_Par->GetGtb(d + 1) * 100 + fMap_Par->GetSiderem(d + 1) * 10 + 2;
            file << detID * 10000 << "\n";
            for (Int_t i = 0; i < fNumStrips; i++)
            {
                const auto value = static_cast<Int_t>(8. * getValue(fPedestals[d * fNumStrips + i]));
                file << TString::Format("%4x ", static_cast<UInt_t>(value));
                if ((i + 1) % StripsPerLine == 0)
                {
                    file << "\n";
                }
            }
        }
    };

    writeFile("sidped.txt", [](const Pedestal& pedestal) { return pedestal.mean; });
    writeFile("sidsig_r.txt",
              [&](const Pedestal& pedestal) { return std::min(threshold1 * pedestal.sigma, cn_limit); });
    writeFile("sidsig.txt", [&](const Pedestal& pedestal) { return threshold2 * pedestal.sigma; });
}

//------------------
void R3BAmsMapped2StripCalPar::SearchPedestals()
{
    R3BLOG(info, "Search pedestals");

    fStrip_Par->SetNumDets(fNumDets);
    fStrip_Par->SetNumStrips(fNumStrips);
    fStrip_Par->SetNumStripsS(fNumStripsS);
    fStrip_Par->SetNumStripsK(fNumStripsK);
    fStrip_Par->SetNumParametersFit(NbParams);
    fStrip_Par->GetStripCalParams()->Set(NbParams * fNumStrips * fNumDets);
    fPedestals.assign(fNumDets * fNumStrips, {});

    auto* canvas = new TCanvas("AMS", "", 0, 0, 800, 1000); // NOLINT, owned by ROOT
    canvas->Divide(2, (fNumDets + 1) / 2);

    for (Int_t d = 0; d < fNumDets; d++)
    {
        std::vector<Double_t> strips(fNumStrips, 0.);
        std::vector<Double_t> sigmas(fNumStrips, 0.);
        for (Int_t i = 0; i < fNumStrips; i++)
        {
            const auto index = d * fNumStrips + i;
            auto* hist = fh_Map_energy_strip[index];

            // By default, dead strip
            Double_t mean = -1.;
            Double_t sigma = 0.;
            if (hist->GetEntries() > fMinStadistics)
            {
                // Bins with a number of counts less than 30% of the maximum are set to zero
                const auto minCounts = 0.3 * hist->GetMaximum();
                for (Int_t bin = 1; bin <= fMapHistos_bins; bin++)
                {
                    if (hist->GetBinContent(bin) < minCounts)
                    {
                        hist->SetBinContent(bin, 0);
                    }
                }

                TF1 fit("f1", "gaus", fMapHistos_left, fMapHistos_right);
                hist->Fit(&fit, "RQ0");

                // Parameters for DAQ
                fPedestals[index] = { fit.GetParameter(1), fit.GetParameter(2) };
                strips[i] = i;
                sigmas[i] = fit.GetParameter(2);

                fStrip_Par->SetStripCalParams(fit.GetParameter(0), index * NbParams);
                if (fit.GetParameter(2) < fMaxSigma && fit.GetParameter(2) > 0.1)
                {
                    mean = fit.GetParameter(1);
                    sigma = fit.GetParameter(2);
                }
            }
            else
            {
                R3BLOG(warn, "Histogram not fitted, detector: " << d + 1 << ", strip: " << i + 1);
            }
            fStrip_Par->SetStripCalParams(mean, index * NbParams + 1);
            fStrip_Par->SetStripCalParams(sigma, index * NbParams + 2);
        }

        // Draw sigma for pedestals
        const auto name = TString::Format("AMS_%d", d);
        auto* graph = new TGraph(fNumStrips, strips.data(), sigmas.data()); // NOLINT, owned by the canvas
        graph->SetTitle(name);
        graph->SetMarkerStyle(20);
        graph->SetMarkerColor(4);

        auto* frame = R3B::root_owned<TH1F>(name, name, 1044, -10, 1034);
        frame->SetMinimum(0);
        frame->SetMaximum(20);
        frame->GetXaxis()->SetTitle("Strip number");
        frame->GetYaxis()->SetTitle("Sigma [ADC units]");
        for (auto* axis : { frame->GetXaxis(), frame->GetYaxis() })
        {
            axis->SetTitleOffset(1.4);
            axis->CenterTitle(true);
        }
        graph->SetHistogram(frame);
        canvas->cd(d + 1);
        graph->Draw("ap");
    }
    canvas->Write();
    fStrip_Par->setChanged();
}

ClassImp(R3BAmsMapped2StripCalPar)
