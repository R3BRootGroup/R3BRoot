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
// -----         R3BMwpcDigitizer source file             -----
// -----      Created 03/11/19 by JL Rodriguez            -----
// ------------------------------------------------------------

#include "R3BMwpcDigitizer.h"
#include "R3BLogger.h"
#include "R3BMCTrack.h"
#include "R3BMwpcHitData.h"
#include "R3BMwpcPoint.h"
#include "R3BTGeoPar.h"

#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

#include <TMath.h>
#include <TRandom.h>

// R3BMwpcDigitizer: Default Constructor --------------------------
R3BMwpcDigitizer::R3BMwpcDigitizer()
    : R3BMwpcDigitizer("R3BMwpcDigitizer", 1)
{
}

// R3BMwpcDigitizer: Standard Constructor --------------------------
R3BMwpcDigitizer::R3BMwpcDigitizer(const TString& name, Int_t iVerbose)
    : FairTask(name + "Digi", iVerbose)
    , fDetName(name)
{
}

// R3BMwpcDigitizer: Destructor ----------------------------
R3BMwpcDigitizer::~R3BMwpcDigitizer() = default;

void R3BMwpcDigitizer::SetParContainers()
{
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fMwpcGeoPar = dynamic_cast<R3BTGeoPar*>(rtdb->getContainer(fDetName + "GeoPar"));
    if (!fMwpcGeoPar)
    {
        R3BLOG(error, "Could not get access to " << fDetName << "GeoPar container.");
    }
    else
    {
        R3BLOG(info, "Container " << fDetName << "GeoPar found.");
    }
}

void R3BMwpcDigitizer::SetParameter()
{
    fsigma_x = static_cast<Float_t>(fMwpcGeoPar->GetSigmaX());
    fsigma_y = static_cast<Float_t>(fMwpcGeoPar->GetSigmaY());

    fRot = TRotation(); // start from the identity, this method is also called by ReInit
    fRot.RotateX(-fMwpcGeoPar->GetRotX() * TMath::DegToRad());
    fRot.RotateY(-fMwpcGeoPar->GetRotY() * TMath::DegToRad());
    fRot.RotateZ(-fMwpcGeoPar->GetRotZ() * TMath::DegToRad());

    fTrans.SetXYZ(fMwpcGeoPar->GetPosX(), fMwpcGeoPar->GetPosY(), fMwpcGeoPar->GetPosZ());
}

// ----   Public method Init  -----------------------------------------
InitStatus R3BMwpcDigitizer::Init()
{
    R3BLOG(info, " for " << fDetName);

    // Get input array
    auto* ioman = FairRootManager::Instance();
    if (!ioman)
    {
        R3BLOG(fatal, "FairRootManager not found");
        return kFATAL;
    }

    if (!fMwpcGeoPar)
    {
        R3BLOG(fatal, fDetName << "GeoPar container not found");
        return kFATAL;
    }

    fMCTrack = dynamic_cast<TClonesArray*>(ioman->GetObject("MCTrack"));
    fMwpcPoints = dynamic_cast<TClonesArray*>(ioman->GetObject(fDetName + "Point"));
    if (!fMCTrack || !fMwpcPoints)
    {
        R3BLOG(fatal, "MCTrack or " << fDetName << "Point not found");
        return kFATAL;
    }

    // Register output array fMwpcHits
    fMwpcHits = std::make_unique<TClonesArray>("R3BMwpcHitData");
    ioman->Register(fDetName + "HitData", "Digital response in " + fDetName, fMwpcHits.get(), kTRUE);

    SetParameter();
    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BMwpcDigitizer::Exec(Option_t* /*option*/)
{
    constexpr Int_t MinPdgCode = 1000080160; // Z=8 and A=16

    Reset();

    // Reading the Input -- Point Data --
    const auto nHits = fMwpcPoints->GetEntriesFast();
    if (nHits == 0)
    {
        return;
    }

    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* point = dynamic_cast<const R3BMwpcPoint*>(fMwpcPoints->At(i));
        const auto* track = point ? dynamic_cast<const R3BMCTrack*>(fMCTrack->At(point->GetTrackID())) : nullptr;
        if (!track || track->GetPdgCode() <= MinPdgCode)
        {
            continue;
        }

        // Center of the track in the detector (cm)
        TVector3 position((point->GetXIn() + point->GetXOut()) / 2.,
                          (point->GetYIn() + point->GetYOut()) / 2.,
                          (point->GetZIn() + point->GetZOut()) / 2.);

        // Position in the frame of the detector
        position = fRot * (position - fTrans);

        AddHitData(position.X() * 10. + gRandom->Gaus(0., fsigma_x),
                   position.Y() * 10. + gRandom->Gaus(0., fsigma_y)); // mm
    }

    LOG(info) << "R3B" << fDetName << "Digitizer: " << fMwpcHits->GetEntriesFast()
              << " points registered in this event";
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMwpcDigitizer::ReInit()
{
    SetParContainers();
    SetParameter();
    return kSUCCESS;
}

// -----   Public method Reset   -----------------------------------------------
void R3BMwpcDigitizer::Reset()
{
    R3BLOG(debug1, " for " << fDetName);
    if (fMwpcHits)
    {
        fMwpcHits->Clear();
    }
}

// -----   Private method AddHitData  -------------------------------------------
R3BMwpcHitData* R3BMwpcDigitizer::AddHitData(Double_t x, Double_t y)
{
    // It fills the R3BMwpcHitData
    auto& clref = *fMwpcHits;
    return new (clref[clref.GetEntriesFast()]) R3BMwpcHitData(x, y);
}

ClassImp(R3BMwpcDigitizer)
