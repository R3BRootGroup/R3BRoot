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

// Musli headers
#include "R3BMusliMapped2CalPar.h"
#include "R3BLogger.h"
#include "R3BMusliCalPar.h"
#include "R3BMusliLayout.h"
#include "R3BMusliMappedData.h"
#include "R3BMwpcHitData.h"
#include "R3BShared.h"
#include "R3BTGeoPar.h"

// FAIR headers
#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// ROOT headers
#include <TClonesArray.h>
#include <TF1.h>
#include <TH2D.h>
#include <TProfile.h>

#include <algorithm>
#include <array>
#include <optional>

namespace
{
    // X position [mm] of the hit in a Mwpc, only for the events with one hit
    std::optional<Double_t> GetMwpcX(const TClonesArray& hits, const R3BTGeoPar* geo)
    {
        if (hits.GetEntriesFast() != 1 || !geo)
        {
            return std::nullopt;
        }
        const auto* hit = dynamic_cast<const R3BMwpcHitData*>(hits.At(0));
        if (!hit)
        {
            return std::nullopt;
        }
        return hit->GetX() + geo->GetPosX();
    }

    // Position in Z [mm] of the center of each group of anodes. posZ is the center of the chamber in cm
    // REMINDER :
    // for fSignal = [1..8]  8 groups of 2 anodes (width 2A = 50 mm)
    // for fSignal = [9..12] 4 groups of 4 anodes (width of 4A = 100 mm)
    // for fSignal = [13,14] 2 groups of 8 anodes (width of 8A = 200 mm)
    // for fSignal = [15]    1 group of 16 anodes (width of 16A = 400 mm = active volume)
    std::array<Double_t, R3B::Musli::NbGroups> GetGroupsPosZ(Double_t posZ)
    {
        std::array<Double_t, R3B::Musli::NbGroups> zpos{};
        for (Int_t i = 0; i < 8; i++)
        {
            zpos[i] = posZ * 10. - 175. + i * 50.;
        }
        for (Int_t i = 8; i < 12; i++)
        {
            zpos[i] = posZ * 10. - 150. + (i - 8) * 100.;
        }
        for (Int_t i = 12; i < 14; i++)
        {
            zpos[i] = posZ * 10. - 100. + (i - 12) * 200.;
        }
        zpos[14] = posZ * 10.;
        return zpos;
    }
} // namespace

// R3BMusliMapped2CalPar: Default Constructor --------------------------
R3BMusliMapped2CalPar::R3BMusliMapped2CalPar()
    : R3BMusliMapped2CalPar("R3BMusliMapped2CalPar", 1, "Mwpc1", "Mwpc2")
{
}

// R3BMusliMapped2CalPar: Standard Constructor --------------------------
R3BMusliMapped2CalPar::R3BMusliMapped2CalPar(const TString& name,
                                             Int_t iVerbose,
                                             const TString& namedeta,
                                             const TString& namedetb)
    : FairTask(name, iVerbose)
    , fNameDetA(namedeta)
    , fNameDetB(namedetb)
{
}

void R3BMusliMapped2CalPar::SetParContainers()
{
    // Parameter Container
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    const auto getGeoPar = [rtdb](const TString& name)
    {
        auto* geo = dynamic_cast<R3BTGeoPar*>(rtdb->getContainer(name));
        R3BLOG_IF(error, !geo, "Could not access to " << name << " container");
        return geo;
    };

    fMusliGeo_Par = getGeoPar("MusliGeoPar");
    fMwAGeo_Par = getGeoPar(fNameDetA + "GeoPar");
    fMwBGeo_Par = getGeoPar(fNameDetB + "GeoPar");
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BMusliMapped2CalPar::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(error, "FairRootManager not found");
        return kFATAL;
    }

    const auto getArray = [rootManager](const TString& name)
    {
        auto* array = dynamic_cast<TClonesArray*>(rootManager->GetObject(name));
        R3BLOG_IF(error, !array, name << " not found");
        return array;
    };

    fMusliMappedDataCA = getArray("MusliMappedData");
    fMwAHitDataCA = getArray(fNameDetA + "HitData"); // hit data of the first Mwpc (A)
    fMwBHitDataCA = getArray(fNameDetB + "HitData"); // hit data of the second Mwpc (B)
    if (!fMusliMappedDataCA || !fMwAHitDataCA || !fMwBHitDataCA)
    {
        return kFATAL;
    }

    // for the future calibration parameters
    auto* rtdb = FairRuntimeDb::instance();
    if (!rtdb)
    {
        R3BLOG(error, "FairRuntimeDb not found");
        return kFATAL;
    }

    fCal_Par = dynamic_cast<R3BMusliCalPar*>(rtdb->getContainer("musliCalPar"));
    if (!fCal_Par)
    {
        R3BLOG(error, "Couldn't get handle on musliCalPar container");
        return kFATAL;
    }

    // define the 2D histograms for the position calibration of the MusLI
    fh2_XvsDT.clear();
    for (Int_t i = 0; i < fNumGroupsAnodes; i++)
    {
        const auto name = TString::Format("Musli_XvsDT_GroupAnode%02d", i);
        fh2_XvsDT.push_back(R3B::root_owned<TH2D>(name, name, 1200, 0, 24000, 1300, -20, 110));
    }

    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMusliMapped2CalPar::ReInit()
{
    SetParContainers();
    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BMusliMapped2CalPar::Exec(Option_t* /*option*/)
{
    using R3B::Musli::Tref;

    const auto nHits = fMusliMappedDataCA->GetEntriesFast();
    if (nHits == 0 || fNumSignals <= Tref)
    {
        return;
    }

    // Multiplicity (up to fMaxMult) and time of the first hit of each signal
    std::vector<Int_t> mult(fNumSignals, 0);
    std::vector<Double_t> time(fNumSignals, 0.);
    for (Int_t ihit = 0; ihit < nHits; ihit++)
    {
        const auto* mapped = dynamic_cast<const R3BMusliMappedData*>(fMusliMappedDataCA->At(ihit));
        if (!mapped)
        {
            continue;
        }

        const auto index = static_cast<Int_t>(mapped->GetSignal()) - 1; // 0-based [0..17]
        if (index < 0 || index >= fNumSignals)
        {
            R3BLOG(warn, "Signal id is " << mapped->GetSignal());
            continue;
        }

        if (mult[index] < fMaxMult)
        {
            if (mult[index] == 0)
            {
                time[index] = mapped->GetTime();
            }
            mult[index]++;
        }
    }

    // Continue only if there is only one TREF signal
    if (mult[Tref] != 1)
    {
        return;
    }

    // Reading the Input -- Mwpc Hit Data -- only if one (X,Y) hit in each Mwpc
    const auto xMwA = GetMwpcX(*fMwAHitDataCA, fMwAGeo_Par);
    const auto xMwB = GetMwpcX(*fMwBHitDataCA, fMwBGeo_Par);
    if (!xMwA || !xMwB || !fMusliGeo_Par)
    {
        return;
    }

    // --- Calibration from Time at Mapped level to dt_cal in [mm] at CAL level
    const Double_t slope = (*xMwB - *xMwA) / (fMwBGeo_Par->GetPosZ() - fMwAGeo_Par->GetPosZ());
    const auto musliZpos = GetGroupsPosZ(fMusliGeo_Par->GetPosZ());

    // Calculating the raw drift times and fill histograms
    const auto nGroups = std::min({ fNumGroupsAnodes, R3B::Musli::NbGroups, static_cast<Int_t>(fh2_XvsDT.size()) });
    for (Int_t i = 0; i < nGroups; i++)
    {
        if (mult[i] == 1)
        {
            const Double_t dtraw = time[i] - time[Tref];
            // position in X extrapolated from MwA & MwB
            const Double_t xpos = *xMwA + slope * (musliZpos[i] - fMwAGeo_Par->GetPosZ());
            fh2_XvsDT[i]->Fill(dtraw, xpos);
        }
    }
}

void R3BMusliMapped2CalPar::CalculatePosCalPar()
{
    R3BLOG(info, "");

    for (Int_t i = 0; i < static_cast<Int_t>(fh2_XvsDT.size()); i++)
    {
        if (fh2_XvsDT[i]->Integral() <= fMinStatistics)
        {
            continue;
        }

        auto* fit = R3B::root_owned<TF1>(
            TString::Format("pol1_XvsDT_GroupAnode%02d", i), "[0]+[1]*x", fLim_DTrawMin, fLim_DTrawMax);
        auto* profile = fh2_XvsDT[i]->ProfileX(TString::Format("pfx_XvsDT_GroupAnode%02d", i));
        profile->Fit(fit, "R+");

        const auto signal = i + 1;                                                     // 1-based
        fCal_Par->SetPosParams(static_cast<Float_t>(fit->GetParameter(0)), signal, 0); // offset alignment
        fCal_Par->SetPosParams(static_cast<Float_t>(fit->GetParameter(1)), signal, 1); // drift velocity
    }
}

void R3BMusliMapped2CalPar::FinishTask()
{
    fCal_Par->SetNumSignals(fNumSignals);
    fCal_Par->SetNumGroupsAnodes(fNumGroupsAnodes);
    fCal_Par->SetMaxMult(fMaxMult);
    fCal_Par->SetNumParamsEneFit(fNumParamsEneFit);
    fCal_Par->SetNumParamsPosFit(fNumParamsPosFit);
    CalculatePosCalPar();

    fCal_Par->printParams();

    fCal_Par->setChanged();
}

ClassImp(R3BMusliMapped2CalPar)
