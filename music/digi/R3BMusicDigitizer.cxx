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

// ----------------------------------------------------------------
// -----            R3BMusicDigitizer source file             -----
// -----          Created 18/10/21 by JL Rodriguez            -----
// ----------------------------------------------------------------

#include "R3BMusicDigitizer.h"
#include "R3BLogger.h"
#include "R3BMCTrack.h"
#include "R3BMusicCalData.h"
#include "R3BMusicLayout.h"
#include "R3BMusicPoint.h"

#include <FairRootManager.h>

#include <TRandom.h>

#include <array>

// R3BMusicDigitizer: Default Constructor --------------------------
R3BMusicDigitizer::R3BMusicDigitizer()
    : R3BMusicDigitizer("Music", 1)
{
}

// R3BMusicDigitizer: Standard Constructor --------------------------
R3BMusicDigitizer::R3BMusicDigitizer(const TString& name, Int_t iVerbose)
    : FairTask("R3B" + name + "Digitizer", iVerbose)
    , fDetName(name)
{
}

// R3BMusicDigitizer: Destructor ----------------------------
R3BMusicDigitizer::~R3BMusicDigitizer() = default;

// ----   Public method Init  -----------------------------------------
InitStatus R3BMusicDigitizer::Init()
{
    R3BLOG(info, "for " << fDetName);

    // Get input array
    auto* ioman = FairRootManager::Instance();
    if (!ioman)
    {
        R3BLOG(fatal, "FairRootManager not found.");
        return kFATAL;
    }

    fMCTrack = dynamic_cast<TClonesArray*>(ioman->GetObject("MCTrack"));
    fMusicPoints = dynamic_cast<TClonesArray*>(ioman->GetObject(fDetName + "Point"));
    if (!fMCTrack || !fMusicPoints)
    {
        R3BLOG(fatal, "MCTrack or " << fDetName << "Point not found.");
        return kFATAL;
    }

    // Register output array fMusicCal
    fMusicCal = std::make_unique<TClonesArray>("R3BMusicCalData");
    ioman->Register(fDetName + "CalData", "Digital response in " + fDetName, fMusicCal.get(), kTRUE);

    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BMusicDigitizer::Exec(Option_t* /*option*/)
{
    using R3B::Music::NbAnodes;
    constexpr int MinPdgCode = 1000020040; // Z=2 and A=4

    Reset();

    // Reading the Input -- Point Data --
    const auto nHits = fMusicPoints->GetEntriesFast();
    if (nHits == 0)
    {
        return;
    }

    std::array<double, NbAnodes> posX{};
    std::array<double, NbAnodes> eloss{};
    for (int i = 0; i < nHits; i++)
    {
        // Data from Point
        const auto* point = dynamic_cast<const R3BMusicPoint*>(fMusicPoints->At(i));
        if (!point)
        {
            continue;
        }

        const auto anodeId = point->GetDetCopyID() - 1; // 0-based
        if (anodeId < 0 || anodeId >= NbAnodes)
        {
            R3BLOG(warn, "Copy number of the anode is " << point->GetDetCopyID());
            continue;
        }
        eloss[anodeId] += point->GetEnergyLoss() * 1e3; // MeV

        const auto* track = dynamic_cast<const R3BMCTrack*>(fMCTrack->At(point->GetTrackID()));
        if (track && track->GetPdgCode() > MinPdgCode)
        {
            posX[anodeId] = (point->GetXOut() + point->GetXIn()) * 5. + gRandom->Gaus(0., fSigmaX); // mm
        }
    }

    for (int i = 0; i < NbAnodes; i++)
    {
        if (eloss[i] > 0.)
        {
            AddHitData(i + 1, posX[i], eloss[i]); // the anodes are 1-based in the output data
        }
    }

    R3BLOG(info, fMusicCal->GetEntriesFast() << " points registered in this event");
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BMusicDigitizer::ReInit() { return kSUCCESS; }

// -----   Public method Reset   -----------------------------------------------
void R3BMusicDigitizer::Reset()
{
    R3BLOG(debug1, "for " << fDetName);
    if (fMusicCal)
    {
        fMusicCal->Clear();
    }
}

// -----   Private method AddHitData  -------------------------------------------
R3BMusicCalData* R3BMusicDigitizer::AddHitData(int anodeId, double pos, double energy)
{
    // It fills the R3BMusicCalData
    auto& clref = *fMusicCal;
    return new (clref[clref.GetEntriesFast()]) R3BMusicCalData(anodeId, pos, energy);
}

ClassImp(R3BMusicDigitizer)
