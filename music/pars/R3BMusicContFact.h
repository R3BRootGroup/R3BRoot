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

// ------------------------------------------------------------------
// -----             R3BMusicContFact source file               -----
// -----         Created 24/11/19  by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------------

#pragma once

#include <FairContFact.h>

class FairContainer;
class FairParSet;

// Factory for all the parameter containers of libR3BMusic
class R3BMusicContFact : public FairContFact
{
  public:
    R3BMusicContFact();
    ~R3BMusicContFact() override = default;

    FairParSet* createContainer(FairContainer* container) override;

  private:
    void setAllContainers();

  public:
    ClassDefOverride(R3BMusicContFact, 0);
};
