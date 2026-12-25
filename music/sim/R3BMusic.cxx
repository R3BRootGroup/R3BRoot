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
// -----                        R3BMusic source file                   -----
// -----                  Created 08/10/19 by JL Rodriguez             -----
// -------------------------------------------------------------------------

#include "R3BMusic.h"
#include "R3BLogger.h"
#include "R3BMCStack.h"
#include "R3BMusicPoint.h"

#include <FairRootManager.h>
#include <FairVolume.h>

#include <TGeoManager.h>
#include <TVirtualMC.h>
#include <TVirtualMCStack.h>

namespace
{
    constexpr Double_t AtomicMassUnit = 931.4940954; // MeV
} // namespace

// -----   Default constructor
R3BMusic::R3BMusic()
    : R3BMusic("")
{
}

R3BMusic::R3BMusic(const TString& geoFile, const TGeoTranslation& trans, const TGeoRotation& rot)
    : R3BMusic(geoFile, { trans, rot })
{
}

// -----   Standard constructor
R3BMusic::R3BMusic(const TString& geoFile, const TGeoCombiTrans& combi)
    : R3BDetector("R3BMusic", kMUSIC, geoFile, combi)
    , fMusicPoints(std::make_unique<TClonesArray>("R3BMusicPoint"))
{
}

R3BMusic::~R3BMusic() = default;

void R3BMusic::Initialize()
{
    FairDetector::Initialize();

    R3BLOG(info, "");
    R3BLOG(debug, "Vol (McId) def " << TVirtualMC::GetMC()->VolId("Anode"));
}

// -----   Public method ProcessHits  --------------------------------------
Bool_t R3BMusic::ProcessHits(FairVolume* vol)
{
    auto* mc = TVirtualMC::GetMC();

    // The geometry manager can be shared with the tracking, it has to be in the current volume
    gGeoManager->cd(mc->CurrentVolPath());

    if (mc->IsTrackEntering())
    {
        fELoss = 0.;
        fTime = mc->TrackTime() * 1.0e09;
        fLength = mc->TrackLength();
        mc->TrackPosition(fPosIn);
        mc->TrackMomentum(fMomIn);
    }

    // Sum energy loss for all steps in the active volume
    fELoss += mc->Edep();

    // Set additional parameters at exit of active volume. Create R3BMusicPoint.
    if (mc->IsTrackExiting() || mc->IsTrackStop() || mc->IsTrackDisappeared())
    {
        if (fELoss == 0.)
        {
            return kFALSE;
        }

        TLorentzVector posOut;
        TLorentzVector momOut;
        mc->TrackPosition(posOut);
        mc->TrackMomentum(momOut);

        AddPoint(mc->GetStack()->GetCurrentTrackNumber(),
                 vol->getMCid(),
                 vol->getCopyNo(),
                 mc->TrackCharge(),
                 mc->TrackMass() * 1000. / AtomicMassUnit,
                 fPosIn.Vect(),
                 posOut.Vect(),
                 fMomIn.Vect(),
                 momOut.Vect(),
                 fTime,
                 fLength,
                 fELoss);

        // Increment number of MusicPoints for this track
        if (auto* stack = dynamic_cast<R3BStack*>(mc->GetStack()))
        {
            stack->AddPoint(kMUSIC);
        }
        ResetParameters();
    }
    return kTRUE;
}

// -----   Public method EndOfEvent   -----------------------------------------
void R3BMusic::EndOfEvent()
{
    if (fVerboseLevel > 0)
    {
        Print();
    }
    Reset();
}

// -----   Public method Register   -------------------------------------------
void R3BMusic::Register()
{
    R3BLOG(debug, "");
    FairRootManager::Instance()->Register("MusicPoint", GetName(), fMusicPoints.get(), kTRUE);
}

// -----   Public method GetCollection   --------------------------------------
TClonesArray* R3BMusic::GetCollection(Int_t iColl) const { return iColl == 0 ? fMusicPoints.get() : nullptr; }

// -----   Public method Print   ----------------------------------------------
void R3BMusic::Print(Option_t* /*option*/) const
{
    R3BLOG(info, fMusicPoints->GetEntriesFast() << " points registered in this event");
}

// -----   Public method Reset   ----------------------------------------------
void R3BMusic::Reset()
{
    fMusicPoints->Clear();
    ResetParameters();
}

// -----   Private method ResetParameters   -----------------------------------
void R3BMusic::ResetParameters()
{
    fPosIn.SetXYZM(0.0, 0.0, 0.0, 0.0);
    fMomIn.SetXYZM(0.0, 0.0, 0.0, 0.0);
    fTime = 0.;
    fLength = 0.;
    fELoss = 0.;
    fPosIndex = 0;
}

// -----   Private method AddPoint   --------------------------------------------
R3BMusicPoint* R3BMusic::AddPoint(Int_t trackID,
                                  Int_t detID,
                                  Int_t detCopyID,
                                  Double_t charge,
                                  Double_t mass,
                                  const TVector3& posIn,
                                  const TVector3& posOut,
                                  const TVector3& momIn,
                                  const TVector3& momOut,
                                  Double_t time,
                                  Double_t length,
                                  Double_t eLoss)
{
    if (fVerboseLevel > 1)
    {
        R3BLOG(info,
               "at (" << posIn.X() << ", " << posIn.Y() << ", " << posIn.Z() << ") cm,  detector " << detID
                      << ", track " << trackID << ", energy loss " << eLoss * 1e06 << " keV");
    }
    auto& clref = *fMusicPoints;
    return new (clref[clref.GetEntriesFast()])
        R3BMusicPoint(trackID, detID, detCopyID, charge, mass, posIn, posOut, momIn, momOut, time, length, eLoss);
}

// -----  Public method CheckIfSensitive  ----------------------------------
Bool_t R3BMusic::CheckIfSensitive(std::string name) { return name.find("Anode") != std::string::npos; }

ClassImp(R3BMusic)
