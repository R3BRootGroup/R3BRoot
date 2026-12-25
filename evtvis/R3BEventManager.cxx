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

#include "R3BEventManager.h"
#include "R3BCalifaDraw.h"
#include "R3BIonName.h"

#include <FairLogger.h>
#include <TDatabasePDG.h>
#include <TEveManager.h>
#include <TGeoManager.h>
#include <TGeoVolume.h>

#include <string>

R3BEventManager::R3BEventManager()
{
    LOG(info) << "Creating R3B event manager";
    fgInstance = this;
}

R3BEventManager::~R3BEventManager()
{
    if (fgInstance == this)
    {
        fgInstance = nullptr;
    }
}

void R3BEventManager::Init(Int_t visopt, Int_t vislvl, Int_t maxvisnds)
{
    FairEventManager::Init(visopt, vislvl, maxvisnds);

    auto* top = gGeoManager ? gGeoManager->GetTopVolume() : nullptr;
    if (!gEve || !top)
    {
        return;
    }

    if (gGeoManager->GetVolume("CalifaWorld"))
    {
        R3BCalifaDraw::AddToScene(*top, *gEve);
    }
}

void R3BEventManager::AddParticlesToPdgDataBase(Int_t pdgCode)
{
    constexpr int ionOffset = 1000000000; // PDG ion code: 10LZZZAAAI
    constexpr double amuToGeV = 0.93149410;

    auto* pdgDB = TDatabasePDG::Instance();
    if (pdgCode < ionOffset || pdgDB->GetParticle(pdgCode))
    {
        return;
    }

    const int charge = (pdgCode / 10000) % 1000;
    const int massNumber = (pdgCode / 10) % 1000;

    const auto symbol = R3BIonName::GetIonName(charge);
    if (symbol.empty())
    {
        return;
    }

    const auto name = std::string(symbol) + std::to_string(massNumber);
    // TParticlePDG: mass in GeV, charge in units of |e|/3
    pdgDB->AddParticle(name.c_str(), name.c_str(), massNumber * amuToGeV, kTRUE, 0., 3. * charge, "Ion", pdgCode);
}

ClassImp(R3BEventManager)
