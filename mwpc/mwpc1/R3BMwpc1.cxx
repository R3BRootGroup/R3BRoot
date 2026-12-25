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

// --------------------------------------------------------------
// -----                R3BMwpc1 source file                -----
// -----        Created 06/10/19 by J.L. Rodriguez-Sanchez  -----
// --------------------------------------------------------------

#include "R3BMwpc1.h"
#include "R3BLogger.h"
#include "R3BMCStack.h"
#include "R3BMwpcPoint.h"
#include "R3BMwpcSimulation.h"

#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairVolume.h>

#include <TVirtualMC.h>
#include <TVirtualMCStack.h>

R3BMwpc1::R3BMwpc1()
    : R3BMwpc1("")
{
}

R3BMwpc1::R3BMwpc1(const TString& geoFile, const TGeoTranslation& trans, const TGeoRotation& rot)
    : R3BMwpc1(geoFile, { trans, rot })
{
}

R3BMwpc1::R3BMwpc1(const TString& geoFile, const TGeoCombiTrans& combi)
    : R3BDetector("R3BMwpc1", kSOFMWPC1, geoFile, combi)
    , fMwpcPoints(std::make_unique<TClonesArray>("R3BMwpcPoint"))
{
}

R3BMwpc1::~R3BMwpc1() = default;

void R3BMwpc1::Initialize()
{
    FairDetector::Initialize();

    R3BLOG(info, "");
    R3BLOG(debug, "Vol (McId) def " << gMC->VolId("MWPC1"));
}

void R3BMwpc1::SetSpecialPhysicsCuts() { R3BLOG(info, ""); }

// -----   Public method ProcessHits  -----------------------------------------
Bool_t R3BMwpc1::ProcessHits(FairVolume* vol)
{
    if (gMC->IsTrackEntering())
    {
        fELoss = 0.;
        fTime = gMC->TrackTime() * 1.0e09;
        fLength = gMC->TrackLength();
        gMC->TrackPosition(fPosIn);
        gMC->TrackMomentum(fMomIn);
    }

    // Sum energy loss for all steps in the active volume
    fELoss += gMC->Edep();

    // Set additional parameters at exit of active volume. Create R3BMwpcPoint.
    if (gMC->IsTrackExiting() || gMC->IsTrackStop() || gMC->IsTrackDisappeared())
    {
        if (fELoss == 0.)
        {
            return kFALSE;
        }

        TLorentzVector posOut;
        TLorentzVector momOut;
        gMC->TrackPosition(posOut);
        gMC->TrackMomentum(momOut);
        if (gMC->IsTrackExiting())
        {
            R3B::Mwpc::MoveInsideVolume(posOut);
        }

        constexpr Int_t detCopyID = 1;
        AddPoint(gMC->GetStack()->GetCurrentTrackNumber(),
                 vol->getMCid(),
                 detCopyID,
                 fPosIn.Vect(),
                 posOut.Vect(),
                 fMomIn.Vect(),
                 momOut.Vect(),
                 fTime,
                 fLength,
                 fELoss);

        // Increment number of points for this track
        if (auto* stack = dynamic_cast<R3BStack*>(gMC->GetStack()))
        {
            stack->AddPoint(kSOFMWPC1);
        }

        ResetParameters();
    }

    return kTRUE;
}

// -----   Public method EndOfEvent   -----------------------------------------
void R3BMwpc1::EndOfEvent()
{
    if (fVerboseLevel > 0)
    {
        Print();
    }
    Reset();
}

// -----   Public method Register   -------------------------------------------
void R3BMwpc1::Register()
{
    R3BLOG(debug, "");
    FairRootManager::Instance()->Register("Mwpc1Point", GetName(), fMwpcPoints.get(), kTRUE);
}

// -----   Public method GetCollection   --------------------------------------
TClonesArray* R3BMwpc1::GetCollection(Int_t iColl) const { return iColl == 0 ? fMwpcPoints.get() : nullptr; }

// -----   Public method Print   ----------------------------------------------
void R3BMwpc1::Print(Option_t* /*option*/) const
{
    LOG(info) << "R3BMwpc1: " << fMwpcPoints->GetEntriesFast() << " points registered in this event";
}

// -----   Public method Reset   ----------------------------------------------
void R3BMwpc1::Reset()
{
    fMwpcPoints->Clear();
    ResetParameters();
}

void R3BMwpc1::ResetParameters()
{
    fPosIn.SetXYZM(0., 0., 0., 0.);
    fMomIn.SetXYZM(0., 0., 0., 0.);
    fTime = 0.;
    fLength = 0.;
    fELoss = 0.;
    fPosIndex = 0;
}

// -----   Public method CopyClones   -----------------------------------------
void R3BMwpc1::CopyClones(TClonesArray* cl1, TClonesArray* cl2, Int_t offset)
{
    const auto nEntries = cl1->GetEntriesFast();
    R3BLOG(info, nEntries << " entries to add");
    auto& clref = *cl2;
    for (Int_t i = 0; i < nEntries; i++)
    {
        auto* oldpoint = dynamic_cast<R3BMwpcPoint*>(cl1->At(i));
        if (!oldpoint)
        {
            continue;
        }
        oldpoint->SetTrackID(oldpoint->GetTrackID() + offset);
        new (clref[fPosIndex]) R3BMwpcPoint(*oldpoint);
        fPosIndex++;
    }
    R3BLOG(info, cl2->GetEntriesFast() << " merged entries");
}

// -----   Private method AddPoint   ------------------------------------------
R3BMwpcPoint* R3BMwpc1::AddPoint(Int_t trackID,
                                 Int_t detID,
                                 Int_t detCopyID,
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
    auto& clref = *fMwpcPoints;
    return new (clref[clref.GetEntriesFast()])
        R3BMwpcPoint(trackID, detID, detCopyID, posIn, posOut, momIn, momOut, time, length, eLoss);
}

Bool_t R3BMwpc1::CheckIfSensitive(std::string name)
{
    if (name.find("MWPC1") != std::string::npos)
    {
        LOG(debug) << "Found MWPC1 geometry from ROOT file: " << name;
        return kTRUE;
    }
    return kFALSE;
}

ClassImp(R3BMwpc1)
