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

// -------------------------------------------------------------
// -----         R3BMusicCal2Hit source file               -----
// -----    Created 30/11/19  by J.L. Rodriguez-Sanchez    -----
// -------------------------------------------------------------

// Music headers
#include "R3BMusicCal2Hit.h"
#include "R3BLogger.h"
#include "R3BMusicCalData.h"
#include "R3BMusicHitData.h"
#include "R3BMusicHitPar.h"
#include "R3BMusicLayout.h"

// Fair headers
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// ROOT headers
#include <TDecompSVD.h>
#include <TMatrixD.h>
#include <TVectorD.h>

#include <cmath>
#include <vector>

namespace
{
    constexpr size_t MinAnodesAngleFit = 3;

    // Slope of the linear fit to the position X measured in each anode, as a function of its position Z
    Double_t CalculateTheta(std::vector<Double_t>& posZ, std::vector<Double_t>& posX)
    {
        const auto nbAnodes = static_cast<Int_t>(posZ.size());
        TVectorD vectZ;
        vectZ.Use(nbAnodes, posZ.data());
        TVectorD vectX;
        vectX.Use(nbAnodes, posX.data());

        TMatrixD matXZ(nbAnodes, 2);
        TMatrixDColumn(matXZ, 0) = 1.0;
        TMatrixDColumn(matXZ, 1) = vectZ;

        // singular value decomposition of the matrix
        //(generalizes the eigendecomposition of a square normal matrix with an orthonormal eigenbasis
        // to any m x n matrix)
        TDecompSVD svd(matXZ);
        Bool_t isFitOk = kFALSE;
        const TVectorD result = svd.Solve(vectX, isFitOk);
        return result[1];
    }
} // namespace

// R3BMusicCal2Hit: Default Constructor --------------------------
R3BMusicCal2Hit::R3BMusicCal2Hit()
    : R3BMusicCal2Hit("R3BMusicCal2Hit", 1)
{
}

// R3BMusicCal2Hit: Standard Constructor --------------------------
R3BMusicCal2Hit::R3BMusicCal2Hit(const char* name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

// Virtual R3BMusicCal2Hit: Destructor
R3BMusicCal2Hit::~R3BMusicCal2Hit() = default;

void R3BMusicCal2Hit::SetParContainers()
{
    // Parameter Container
    // Reading musicHitPar from FairRuntimeDb
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fCal_Par = dynamic_cast<R3BMusicHitPar*>(rtdb->getContainer("musicHitPar"));
    if (!fCal_Par)
    {
        R3BLOG(error, "Couldn't get handle on musicHitPar container");
    }
    else
    {
        R3BLOG(info, "musicHitPar container open");
    }
}

void R3BMusicCal2Hit::SetParameter()
{
    //--- Parameter Container ---
    fNumAnodes = fCal_Par->GetNumAnodes();  // Number of anodes
    fNumParams = fCal_Par->GetNumParZFit(); // Number of Parameters

    const auto* angCorParams = fCal_Par->GetAngCorPar(); // Array with the angular correction
    fx0_point = angCorParams->GetAt(0);
    fy0_point = angCorParams->GetAt(1);
    frot_ang = angCorParams->GetAt(2);

    R3BLOG(info, "Nb parameters for charge-Z: " << fNumParams);
    if (fNumParams != 2 && fNumParams != 3)
    {
        R3BLOG(error,
               "Parameters for charge-Z cannot be used here, the number of parameters must be 2 or 3, currently it is "
                   << fNumParams);
        return;
    }

    const auto* zParams = fCal_Par->GetZHitPar(); // Array with the charge-Z parameters
    fZ0 = zParams->GetAt(0);
    fZ1 = zParams->GetAt(1);
    fZ2 = fNumParams == 3 ? zParams->GetAt(2) : 0.F;
    R3BLOG(info, "Parameters for charge-Z: " << fZ0 << " : " << fZ1 << " : " << fZ2);
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BMusicCal2Hit::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(error, "FairRootManager not found");
        return kFATAL;
    }

    if (!fCal_Par)
    {
        R3BLOG(error, "musicHitPar container not found");
        return kFATAL;
    }

    fMusicCalDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("MusicCalData"));
    if (!fMusicCalDataCA)
    {
        R3BLOG(error, "MusicCalData not found");
        return kFATAL;
    }

    // OUTPUT DATA
    fMusicHitDataCA = std::make_unique<TClonesArray>("R3BMusicHitData");
    rootManager->Register("MusicHitData", "Music Hit", fMusicHitDataCA.get(), !fOnline);

    SetParameter();
    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMusicCal2Hit::ReInit()
{
    SetParContainers();
    SetParameter();
    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BMusicCal2Hit::Exec(Option_t* /*option*/)
{
    // Reset entries in the output array
    Reset();

    const auto nHits = fMusicCalDataCA->GetEntriesFast();
    if (nHits == 0)
    {
        return;
    }

    // Energy and position in each anode, the last hit is taken for the anodes with several hits
    std::vector<Double_t> energyperanode(fNumAnodes, 0.);
    std::vector<Double_t> dt(fNumAnodes, 0.);
    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* calData = dynamic_cast<const R3BMusicCalData*>(fMusicCalDataCA->At(i));
        if (!calData)
        {
            continue;
        }

        if (!R3B::Music::IsValidAnode(calData->GetAnodeID(), fNumAnodes))
        {
            continue;
        }
        const auto anodeId = calData->GetAnodeID() - 1; // 0-based
        energyperanode[anodeId] = calData->GetEnergy();
        dt[anodeId] = calData->GetDTime();
    }

    // Good anodes, to calculate the mean energy loss and the angle
    std::vector<Double_t> posX;
    std::vector<Double_t> posZ;
    Double_t esum = 0.;
    for (Int_t j = 0; j < fNumAnodes; j++)
    {
        if (energyperanode[j] > 0. && fCal_Par->GetInUse(j + 1) == 1)
        {
            esum += energyperanode[j];
            posX.push_back(dt[j]);
            posZ.push_back(fCal_Par->GetAnodePos(j + 1));
        }
    }
    const auto nbAnodes = posX.size();
    if (nbAnodes == 0)
    {
        return;
    }
    const auto eave = esum / static_cast<Double_t>(nbAnodes);

    // This option is only for simulations
    if (fSim)
    {
        const auto theta = CalculateTheta(posZ, posX);
        const Double_t zhit = fZ0 + fZ1 * std::sqrt(eave);
        if (zhit > 0)
        {
            AddHitData(theta, zhit, eave, nbAnodes > 3 ? posX[3] : 0.); // for tracking
        }
        return;
    }

    if (nbAnodes < MinAnodesAngleFit)
    {
        return;
    }

    const auto theta = CalculateTheta(posZ, posX);

    // Rotation in the plane (theta [mrad], sqrt(E)) to correct the dependence with the angle
    const Double_t angle = frot_ang;
    const Double_t sqrtE =
        fy0_point + (theta * 1000 - fx0_point) * std::sin(angle) + (std::sqrt(eave) - fy0_point) * std::cos(angle);
    const Double_t energy = sqrtE * sqrtE;
    const Double_t zhit = fZ0 + fZ1 * sqrtE + fZ2 * energy;
    if (zhit > 0)
    {
        AddHitData(theta, zhit, energy);
    }
}

// -----   Public method Reset   ------------------------------------------------
void R3BMusicCal2Hit::Reset()
{
    R3BLOG(debug1, "Clearing MusicHitData Structure");
    if (fMusicHitDataCA)
    {
        fMusicHitDataCA->Clear();
    }
}

// -----   Private method AddHitData  --------------------------------------------
R3BMusicHitData* R3BMusicCal2Hit::AddHitData(Double_t theta, Double_t charge_z, Double_t ene_ave, Double_t good_dt)
{
    // It fills the R3BMusicHitData
    auto& clref = *fMusicHitDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BMusicHitData(theta, charge_z, ene_ave, good_dt);
}

ClassImp(R3BMusicCal2Hit)
