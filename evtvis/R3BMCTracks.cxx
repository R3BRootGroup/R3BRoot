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

#include "R3BMCTracks.h"
#include "R3BEventManager.h"

#include <FairLogger.h>
#include <FairRootManager.h>

#include <TClonesArray.h>
#include <TEveManager.h>
#include <TEvePathMark.h>
#include <TEveTrack.h>
#include <TEveTrackPropagator.h>
#include <TEveVector.h>
#include <TGeoTrack.h>
#include <TParticle.h>

#include <algorithm>
#include <cmath>
#include <sstream>
#include <string_view>

namespace
{
    constexpr int ionOffset = 1000000000;  // PDG ion code: 10LZZZAAAI
    constexpr int specialOffset = 5000000; // Above this, FairRoot defines no color
    constexpr Color_t defaultColor = 12;   // Dark gray
    constexpr double maxLineWidth = 15.;

    const TParticle* GetParticle(const TGeoTrack* track)
    {
        return track ? dynamic_cast<const TParticle*>(track->GetParticle()) : nullptr;
    }

    double GetKineticEnergy(const TParticle& particle) // in MeV
    {
        return (particle.Energy() - particle.GetCalcMass()) * 1000.;
    }
} // namespace

R3BMCTracks::R3BMCTracks(const char* name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

InitStatus R3BMCTracks::Init()
{
    fEventManager = R3BEventManager::Instance();
    if (!fEventManager)
    {
        LOG(error) << "R3BMCTracks::Init() R3BEventManager not found. Task will be deactivated";
        SetActive(kFALSE);
        return kERROR;
    }

    fGeoTracks = dynamic_cast<TClonesArray*>(FairRootManager::Instance()->GetObject("GeoTracks"));
    if (!fGeoTracks)
    {
        LOG(error) << "R3BMCTracks::Init() Branch GeoTracks not found (was the simulation run with "
                      "FairRunSim::SetStoreTraj(true)?). Task will be deactivated";
        SetActive(kFALSE);
        return kERROR;
    }

    return kSUCCESS;
}

void R3BMCTracks::Exec(Option_t* /*option*/)
{
    ClearTracks();

    const auto nTracks = fGeoTracks->GetEntriesFast();

    double maxEnergy = 0.; // Highest kinetic energy in this event
    for (Int_t i = 0; i < nTracks; i++)
    {
        if (const auto* particle = GetParticle(dynamic_cast<TGeoTrack*>(fGeoTracks->At(i))))
        {
            maxEnergy = std::max(maxEnergy, GetKineticEnergy(*particle));
        }
    }

    for (Int_t i = 0; i < nTracks; i++)
    {
        auto* geoTrack = dynamic_cast<TGeoTrack*>(fGeoTracks->At(i));
        const auto* particle = GetParticle(geoTrack);
        if (!particle)
        {
            continue;
        }

        const auto pdg = geoTrack->GetPDG();
        const auto energy = GetKineticEnergy(*particle);
        const bool isSecondary = particle->GetMother(0) > -1;

        // Must be done before asking for the particle name
        fEventManager->AddParticlesToPdgDataBase(pdg);

        auto* group = GetTrackGroup(*particle);
        // Owned by the track list. TEveTrack only reads the particle.
        auto* track = new TEveTrack(const_cast<TParticle*>(particle), pdg, group->GetPropagator());
        track->SetLineColor(pdg > specialOffset ? defaultColor : fEventManager->Color(pdg));
        track->SetLineStyle(9);

        if (fEventManager->IsScaleByEnergy() && maxEnergy > 0.)
        {
            const auto width = std::clamp(std::round(energy / maxEnergy * maxLineWidth), 1., maxLineWidth);
            track->SetLineWidth(static_cast<Width_t>(width));
            if (isSecondary)
            {
                track->SetLineStyle(2);
            }
        }

        // Tooltip
        std::ostringstream title;
        title << "PDG: " << pdg << ", name: " << particle->GetTitle() << "\nTrackID: " << i
              << ", MotherID: " << particle->GetMother(0);
        const auto massNumber = pdg >= ionOffset ? (pdg / 10) % 1000 : 0;
        if (massNumber > 0)
        {
            title << "\nMass: " << massNumber << " (A)\nE: " << energy / massNumber << " MeV/u";
        }
        else
        {
            title << "\nMass: " << particle->GetMass() * 1000. << " MeV\nE: " << energy
                  << " MeV\nStrangeness: " << particle->Strangeness();
        }
        title << "\nT: " << particle->T() / 1e-9 << " ns";
        track->SetTitle(title.str().c_str());

        // Trajectory
        for (Int_t n = 0; n < geoTrack->GetNpoints(); n++)
        {
            const auto* point = geoTrack->GetPoint(n); // x, y, z, t
            track->SetPoint(n, point[0], point[1], point[2]);

            TEvePathMarkD mark;
            mark.fV.Set(point[0], point[1], point[2]);
            mark.fTime = point[3];
            if (n == 0)
            {
                mark.fP.Set(particle->Px(), particle->Py(), particle->Pz());
            }
            track->AddPathMark(mark);
        }
        group->AddElement(track);
    }

    gEve->Redraw3D(kFALSE);
}

void R3BMCTracks::ClearTracks()
{
    for (auto* group : fTrackGroups)
    {
        gEve->RemoveElement(group, fEventManager);
    }
    fTrackGroups.clear();
}

TEveTrackList* R3BMCTracks::GetTrackGroup(const TParticle& particle)
{
    const std::string_view name = particle.GetName();
    const auto group = std::find_if(
        fTrackGroups.begin(), fTrackGroups.end(), [&](TEveTrackList* list) { return name == list->GetName(); });
    if (group != fTrackGroups.end())
    {
        return *group;
    }

    // Owned by gEve, which deletes it in ClearTracks()
    auto* newGroup = new TEveTrackList(particle.GetName(), new TEveTrackPropagator());
    newGroup->SetMainColor(fEventManager->Color(particle.GetPdgCode()));
    newGroup->SetRnrLine(kTRUE);
    gEve->AddElement(newGroup, fEventManager);
    fTrackGroups.push_back(newGroup);
    return newGroup;
}

ClassImp(R3BMCTracks)
