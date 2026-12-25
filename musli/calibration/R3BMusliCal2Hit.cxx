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
#include "R3BMusliCal2Hit.h"
#include "R3BFrsData.h"
#include "R3BFrsSciTofCalData.h"
#include "R3BLogger.h"
#include "R3BMusliCalData.h"
#include "R3BMusliHitData.h"
#include "R3BMusliHitPar.h"
#include "R3BMusliLayout.h"
#include "R3BTGeoPar.h"

// Fair headers
#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// ROOT headers
#include <TDecompSVD.h>
#include <TMath.h>
#include <TMatrixD.h>
#include <TVectorD.h>

#include <algorithm>
#include <array>

namespace
{
    constexpr Double_t DefaultPos = -1000.;

    // Data of one group of anodes at CAL level
    struct CalGroup
    {
        Int_t mult = 0;
        Double_t dt = DefaultPos; // first hit
        Double_t energy = 0.;     // first hit
    };
    using CalGroups = std::array<CalGroup, R3B::Musli::NbGroups>;

    // Theta angle [rad] from a linear fit to the position of the pairs of anodes,
    // excluding the first and the last pairs
    Double_t CalculateTheta(const CalGroups& groups, Double_t posZ)
    {
        constexpr int NbPairs = 6;
        std::array<Double_t, NbPairs> musliZpos{};
        std::array<Double_t, NbPairs> musliXpos{};
        for (int i = 0; i < NbPairs; i++)
        {
            // posZ is the center of the chamber in cm
            // width of one anode is 25. mm -> one pair is 50.
            // starts the theta calculation in the middle of the second pair
            //                              i.e.  125 mm. upstream posZ
            musliZpos[i] = posZ * 10. - 125. + i * 50.; // [mm]
            musliXpos[i] = groups[i + 1].dt;            // only the groups with one hit are selected
        }

        TVectorD vectX;
        vectX.Use(NbPairs, musliXpos.data());
        TVectorD vectZ;
        vectZ.Use(NbPairs, musliZpos.data());

        TMatrixD matXZ(NbPairs, 2);
        TMatrixDColumn(matXZ, 0) = 1.0;
        TMatrixDColumn(matXZ, 1) = vectZ;

        TDecompSVD svdFit(matXZ);
        Bool_t isFitOk = kFALSE;
        const TVectorD result = svdFit.Solve(vectX, isFitOk);
        return TMath::ATan(result[1]);
    }
} // namespace

// R3BMusliCal2Hit: Default Constructor --------------------------
R3BMusliCal2Hit::R3BMusliCal2Hit()
    : R3BMusliCal2Hit("R3BMusli Calibrator", 1)
{
}

// R3BMusliCal2Hit: Standard Constructor --------------------------
R3BMusliCal2Hit::R3BMusliCal2Hit(const char* name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

// Virtual R3BMusliCal2Hit: Destructor
R3BMusliCal2Hit::~R3BMusliCal2Hit() = default;

void R3BMusliCal2Hit::SetParContainers()
{
    // Parameter Container
    // Reading musliHitPar from FairRuntimeDb
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fHit_Par = dynamic_cast<R3BMusliHitPar*>(rtdb->getContainer("musliHitPar"));
    if (!fHit_Par)
    {
        R3BLOG(error, "Could not get handle on musliHitPar container");
    }
    else
    {
        R3BLOG(info, "musliHitPar container open");
    }

    // Reading the TGeoPar from the FairRun
    fMusliGeo_Par = dynamic_cast<R3BTGeoPar*>(rtdb->getContainer("MusliGeoPar"));
    R3BLOG_IF(error, !fMusliGeo_Par, "Could not access to MusliGeoPar container");
}

void R3BMusliCal2Hit::SetParameters()
{
    //--- Parameter Container ---
    fNumTypes = fHit_Par->GetNumTypes();
    fNumEcorrBeta = fHit_Par->GetNumParamsEcorrBetaFit();
    fNumZ = fHit_Par->GetNumParamsZFit();

    fEaveVsBetaHitParams = fHit_Par->GetEaveVsBetaHitParams();
    fEcorrBetaHitParams = fHit_Par->GetEcorrBetaHitParams();
    fZHitParams = fHit_Par->GetZHitParams();
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BMusliCal2Hit::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    if (!fHit_Par || !fMusliGeo_Par)
    {
        R3BLOG(fatal, "musliHitPar or MusliGeoPar containers not found");
        return kFATAL;
    }

    fMusliCalDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("MusliCalData"));
    R3BLOG_IF(warn, !fMusliCalDataCA, "MusliCalData not found");

    fFrsDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("FrsSciTofCalData"));
    fFrsSciTofCal = (fFrsDataCA != nullptr);
    if (!fFrsSciTofCal)
    {
        R3BLOG(info, "FrsSciTofCalData not found, try FrsData");
        fFrsDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("FrsData"));
        R3BLOG_IF(info, !fFrsDataCA, "FrsData not found neither");
    }

    // OUTPUT DATA
    fMusliHitDataCA = std::make_unique<TClonesArray>("R3BMusliHitData");
    rootManager->Register("MusliHitData", "MUSLI Hit", fMusliHitDataCA.get(), !fOnline);
    Reset();

    SetParameters();
    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMusliCal2Hit::ReInit()
{
    SetParContainers();
    SetParameters();
    return kSUCCESS;
}

// -----   Private method GetIncomingBeta   -------------------------------------
Double_t R3BMusliCal2Hit::GetIncomingBeta() const
{
    const auto nHits = fFrsDataCA ? fFrsDataCA->GetEntriesFast() : 0;

    if (fFrsSciTofCal && nHits > 0)
    {
        auto beta = fDirectBeta;
        for (Int_t ihit = 0; ihit < nHits; ihit++)
        {
            const auto* hit = dynamic_cast<const R3BFrsSciTofCalData*>(fFrsDataCA->At(ihit));
            if (hit && hit->GetDetIdSta() == fIdS2 && hit->GetDetIdSto() == fIdCaveC)
            {
                beta = hit->GetBeta();
            }
        }
        return beta;
    }

    if (nHits == 1)
    {
        const auto* hit = dynamic_cast<const R3BFrsData*>(fFrsDataCA->At(0));
        return hit ? hit->GetBeta() : 0.;
    }

    return fDirectBeta;
}

// -----   Public method Execution   --------------------------------------------
void R3BMusliCal2Hit::Exec(Option_t* /*option*/)
{
    using namespace R3B::Musli;

    // Reset entries in the output array
    Reset();

    // Reading the Input -- Cal Data --
    if (!fMusliCalDataCA || fMusliCalDataCA->GetEntriesFast() == 0)
    {
        return;
    }

    CalGroups groups;
    const auto nHits = fMusliCalDataCA->GetEntriesFast();
    for (Int_t ihit = 0; ihit < nHits; ihit++)
    {
        const auto* calData = dynamic_cast<const R3BMusliCalData*>(fMusliCalDataCA->At(ihit));
        if (!calData)
        {
            continue;
        }

        const auto index = static_cast<Int_t>(calData->GetSignal()) - 1; // 0-based [0..14]
        if (index < 0 || index >= NbGroups)
        {
            R3BLOG(warn, "Signal id is " << calData->GetSignal());
            continue;
        }

        auto& group = groups[index];
        if (group.mult == 0) // only the groups with one hit are used below
        {
            group.dt = calData->GetDT();
            group.energy = calData->GetEnergy();
        }
        group.mult++;
    }

    // Get the Beta of the incoming beam
    const auto beta = GetIncomingBeta();

    // Calculate and fill the Output -- Hit Data --
    for (Int_t type = 0; type < std::min(fNumTypes, NbTypes); type++)
    {
        const auto& anodes = AnodeTypes[type];

        // Average energy of the groups of anodes with one hit
        Double_t esum = 0.;
        Int_t nbGroups = 0;
        for (Int_t i = anodes.first; i < anodes.first + anodes.nbGroups; i++)
        {
            if (groups[i].mult == 1 && groups[i].energy > 0)
            {
                esum += groups[i].energy;
                nbGroups++;
            }
        }
        if (nbGroups == 0)
        {
            continue;
        }
        const Double_t eave = esum / nbGroups;

        // Rough position in the center of the detector, from the two central groups
        Double_t xpos = DefaultPos;
        if (anodes.nbGroups == 1)
        {
            xpos = groups[anodes.first].dt;
        }
        else
        {
            const auto& left = groups[anodes.first + anodes.nbGroups / 2 - 1];
            const auto& right = groups[anodes.first + anodes.nbGroups / 2];
            if (left.mult == 1 && right.mult == 1)
            {
                xpos = 0.5 * (left.dt + right.dt);
            }
        }

        // Theta only for type = 1 and one ion only along the full Z path in the music
        Double_t theta = DefaultPos;
        if (type == 0 && nbGroups == anodes.nbGroups)
        {
            theta = CalculateTheta(groups, fMusliGeo_Par->GetPosZ());
        }

        // Correct the energy with the velocity and get the atomic number
        const Double_t energy = eave * fEaveVsBetaHitParams->GetAt(type) /
                                BetaCorr_std(beta,
                                             fEcorrBetaHitParams->GetAt(type * fNumEcorrBeta),
                                             fEcorrBetaHitParams->GetAt(type * fNumEcorrBeta + 1));
        if (energy > 0)
        {
            const auto charge = SqrtE2Z(std::sqrt(energy),
                                        fZHitParams->GetAt(type * fNumZ),
                                        fZHitParams->GetAt(type * fNumZ + 1),
                                        fZHitParams->GetAt(type * fNumZ + 2));
            AddHitData(type + 1, energy, charge, xpos, theta);
        }
    }
}

// -----   Public method Reset   ------------------------------------------------
void R3BMusliCal2Hit::Reset()
{
    R3BLOG(debug1, "Clearing MusliHitData Structure");
    if (fMusliHitDataCA)
    {
        fMusliHitDataCA->Clear();
    }
}

// -----   Private method AddHitData  --------------------------------------------
R3BMusliHitData* R3BMusliCal2Hit::AddHitData(UInt_t type,
                                             Double_t energy,
                                             Double_t charge,
                                             Double_t xpos,
                                             Double_t theta)
{
    // It fills the R3BMusliHitData
    auto& clref = *fMusliHitDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BMusliHitData(type, energy, charge, xpos, theta);
}

ClassImp(R3BMusliCal2Hit)
