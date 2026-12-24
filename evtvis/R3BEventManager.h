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

#include <FairEventManager.h>

class R3BEventManager : public FairEventManager
{
  public:
    R3BEventManager();
    ~R3BEventManager() override;

    [[nodiscard]] static R3BEventManager* Instance() { return fgInstance; }

    void Init(Int_t visopt = 1, Int_t vislvl = 5, Int_t maxvisnds = 10000) override;
    void AddParticlesToPdgDataBase(Int_t pdgCode = 0) override;

    void SetScaleByEnergy(bool scale) { fScaleByEnergy = scale; }
    [[nodiscard]] bool IsScaleByEnergy() const { return fScaleByEnergy; }

  private:
    bool fScaleByEnergy = false;

    inline static R3BEventManager* fgInstance = nullptr;

    ClassDefOverride(R3BEventManager, 1);
};
