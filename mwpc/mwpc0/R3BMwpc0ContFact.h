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

#include <FairContFact.h>

class FairContainer;
class FairParSet;

// Factory for all the parameter containers of MWPC0
class R3BMwpc0ContFact : public FairContFact
{
  public:
    R3BMwpc0ContFact();
    ~R3BMwpc0ContFact() override = default;

    FairParSet* createContainer(FairContainer* container) override;

  private:
    void setAllContainers();

  public:
    ClassDefOverride(R3BMwpc0ContFact, 0);
};
