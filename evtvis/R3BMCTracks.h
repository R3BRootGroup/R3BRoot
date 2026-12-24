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

#pragma once

#include <FairTask.h>
#include <vector>

class R3BEventManager;
class TClonesArray;
class TEveTrackList;
class TParticle;

/** Draws the Monte Carlo trajectories stored in the "GeoTracks" branch. **/
class R3BMCTracks : public FairTask
{
  public:
    explicit R3BMCTracks(const char* name = "R3BMCTracks", Int_t iVerbose = 1);
    ~R3BMCTracks() override = default;

    R3BMCTracks(const R3BMCTracks&) = delete;
    R3BMCTracks& operator=(const R3BMCTracks&) = delete;

    InitStatus Init() override;
    void Exec(Option_t* option) override;

  private:
    /** Remove the tracks of the previous event **/
    void ClearTracks();

    /** Track list of this kind of particle, created if it does not exist yet **/
    TEveTrackList* GetTrackGroup(const TParticle& particle);

    TClonesArray* fGeoTracks = nullptr;       //! Input array of TGeoTrack
    R3BEventManager* fEventManager = nullptr; //!
    std::vector<TEveTrackList*> fTrackGroups; //! Owned by gEve

    ClassDefOverride(R3BMCTracks, 2);
};
