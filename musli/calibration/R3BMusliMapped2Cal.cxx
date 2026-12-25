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
#include "R3BMusliMapped2Cal.h"
#include "R3BEventHeader.h"
#include "R3BLogger.h"
#include "R3BMusliCalData.h"
#include "R3BMusliCalPar.h"
#include "R3BMusliLayout.h"
#include "R3BMusliMappedData.h"

// Fair headers
#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

#include <cmath>
#include <vector>

namespace
{
    struct RawHit
    {
        Double_t energy = 0.;
        Double_t time = 0.;

        [[nodiscard]] bool IsValid() const { return time > 0 && energy > 0; }
    };

    struct RawSignal
    {
        Int_t mult = 0;           // number of hits of the signal in the event
        std::vector<RawHit> hits; // only the first fMaxMult hits
    };

    // Polynomial calibration of a group: p0 + p1 * x + p2 * x^2 + ...
    Double_t EvalPolynomial(const TArrayF& params, Int_t nbParams, Int_t group, Double_t value)
    {
        Double_t result = 0.;
        for (Int_t deg = 0; deg < nbParams; deg++)
        {
            result += params.GetAt(nbParams * group + deg) * std::pow(value, deg);
        }
        return result;
    }
} // namespace

// R3BMusliMapped2Cal: Default Constructor --------------------------
R3BMusliMapped2Cal::R3BMusliMapped2Cal()
    : R3BMusliMapped2Cal("R3BMusli Calibrator", 1)
{
}

// R3BMusliMapped2Cal: Standard Constructor --------------------------
R3BMusliMapped2Cal::R3BMusliMapped2Cal(const char* name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

// Virtual R3BMusliMapped2Cal: Destructor
R3BMusliMapped2Cal::~R3BMusliMapped2Cal() = default;

void R3BMusliMapped2Cal::SetParContainers()
{
    // Parameter Container
    // Reading musliCalPar from FairRuntimeDb
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fCal_Par = dynamic_cast<R3BMusliCalPar*>(rtdb->getContainer("musliCalPar"));
    if (!fCal_Par)
    {
        R3BLOG(error, "Couldn't get handle on musliCalPar container");
    }
    else
    {
        R3BLOG(info, "musliCalPar container open");
    }
}

void R3BMusliMapped2Cal::SetParameters()
{
    //--- Parameter Container ---
    fNumSignals = fCal_Par->GetNumSignals();           // Number of signals at Mapped
    fNumGroupsAnodes = fCal_Par->GetNumGroupsAnodes(); // Number of groups of anodes
    fNumParamsEneFit = fCal_Par->GetNumParamsEneFit(); // Number of ene calib params per group of anodes
    fNumParamsPosFit = fCal_Par->GetNumParamsPosFit(); // Number of pos calib params per group of anodes
    fMaxMult = fCal_Par->GetMaxMult();                 // maximum number of hit per output channel

    fEneCalParams = fCal_Par->GetEneCalParams();         // ene calibration parameters
    fPosCalParams = fCal_Par->GetPosCalParams();         // pos calibration parameters
    fMultHitCalParams = fCal_Par->GetMultHitCalParams(); // dtraw limits for the multi-hit analysis
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BMusliMapped2Cal::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    if (!fCal_Par)
    {
        R3BLOG(fatal, "musliCalPar container not found");
        return kFATAL;
    }

    fHeader = dynamic_cast<R3BEventHeader*>(rootManager->GetObject("EventHeader."));
    if (!fHeader && fUseMultHit) // Tstart is only needed for the multi-hit events
    {
        R3BLOG(fatal, "EventHeader. not found, it is needed for the multi-hit analysis");
        return kFATAL;
    }

    fMusliMappedDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("MusliMappedData"));
    if (!fMusliMappedDataCA)
    {
        R3BLOG(fatal, "MusliMappedData not found");
        return kFATAL;
    }

    // OUTPUT DATA
    fMusliCalDataCA = std::make_unique<TClonesArray>("R3BMusliCalData");
    rootManager->Register("MusliCalData", "MUSLI Cal", fMusliCalDataCA.get(), !fOnline);
    Reset();

    SetParameters();
    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMusliMapped2Cal::ReInit()
{
    SetParContainers();
    SetParameters();
    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BMusliMapped2Cal::Exec(Option_t* /*option*/)
{
    using R3B::Musli::Tref;

    // Reset entries in the output array
    Reset();

    // Reading the Input -- Mapped Data --
    const auto nHits = fMusliMappedDataCA->GetEntriesFast();
    if (nHits == 0)
    {
        return;
    }

    std::vector<RawSignal> signals(fNumSignals);
    for (Int_t ihit = 0; ihit < nHits; ihit++)
    {
        const auto* mapped = dynamic_cast<const R3BMusliMappedData*>(fMusliMappedDataCA->At(ihit));
        if (!mapped)
        {
            continue;
        }

        const auto index = static_cast<Int_t>(mapped->GetSignal()) - 1; // 0-based signal Id
        if (index < 0 || index >= fNumSignals)
        {
            R3BLOG(warn, "Signal id is " << mapped->GetSignal());
            continue;
        }

        auto& signal = signals[index];
        if (signal.mult < fMaxMult)
        {
            signal.hits.push_back(
                { static_cast<Double_t>(mapped->GetEnergy()), static_cast<Double_t>(mapped->GetTime()) });
        }
        signal.mult++;
    }

    if (fNumGroupsAnodes > fNumSignals || fNumSignals <= Tref)
    {
        return;
    }

    const auto& tref = signals[Tref];
    for (Int_t group = 0; group < fNumGroupsAnodes; group++)
    {
        const auto& signal = signals[group];
        if (signal.hits.empty()) // no data
        {
            continue;
        }

        // One or two Tref and one signal with real values
        // hot fix for s091 and s118 due to a bad cable: the first Tref hit is the good one
        if (!tref.hits.empty() && tref.mult <= 2 && signal.mult == 1 && signal.hits.front().IsValid())
        {
            const auto& hit = signal.hits.front();
            CalibrateHit(group, hit.time - tref.hits.front().time, hit.energy);
        }
        else if (fUseMultHit && (tref.mult > 1 || signal.mult > 1))
        {
            R3BLOG(debug1, "Multi-hit case");

            // Search for the good Tref
            Double_t goodTref = -1.;
            Int_t nbTref = 0;
            if (tref.mult == 1)
            {
                nbTref = 1;
                goodTref = tref.hits.front().time;
            }
            else if (tref.mult > 1)
            {
                goodTref = tref.hits.front().time;
                for (const auto& hit : tref.hits)
                {
                    // TO DO : need to add some comments to explain this condition
                    const Double_t cfdTime = (hit.time * 25. / 256.) - fHeader->GetTStart();
                    if (cfdTime > fWinL && cfdTime < fWinR)
                    {
                        nbTref++;
                        goodTref = hit.time;
                    }
                }
            }

            if (nbTref != 1 || goodTref <= 0 || signal.mult >= fMaxMult)
            {
                continue;
            }

            const auto dtrawMin = fMultHitCalParams->GetAt(fNumParamsMultHit * group);
            const auto dtrawMax = fMultHitCalParams->GetAt(fNumParamsMultHit * group + 1);
            for (const auto& hit : signal.hits)
            {
                const Double_t dtraw = hit.time - goodTref;
                if (hit.IsValid() && dtraw > dtrawMin && dtraw < dtrawMax)
                {
                    CalibrateHit(group, dtraw, hit.energy);
                }
            }
        }
    }
}

// -----   Private method CalibrateHit   ----------------------------------------
void R3BMusliMapped2Cal::CalibrateHit(Int_t group, Double_t dtraw, Double_t eraw)
{
    const auto dtcal = EvalPolynomial(*fPosCalParams, fNumParamsPosFit, group, dtraw);
    const auto ecal = EvalPolynomial(*fEneCalParams, fNumParamsEneFit, group, eraw);
    if (ecal > 0.)
    {
        AddCalData(group + 1, dtcal, ecal);
    }
}

// -----   Public method Reset   ------------------------------------------------
void R3BMusliMapped2Cal::Reset()
{
    R3BLOG(debug1, "Clearing MusliCalData Structure");
    if (fMusliCalDataCA)
    {
        fMusliCalDataCA->Clear();
    }
}

// -----   Private method AddCalData  --------------------------------------------
R3BMusliCalData* R3BMusliMapped2Cal::AddCalData(UInt_t signal, Double_t dt, Double_t energy)
{
    // It fills the R3BMusliCalData
    auto& clref = *fMusliCalDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BMusliCalData(signal, dt, energy);
}

ClassImp(R3BMusliMapped2Cal)
