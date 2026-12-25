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
// -----                     R3BMwpc0Cal2Hit                    -----
// -----          Created 09/10/19 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TClonesArray.h>

#include <memory>
#include <string>

class R3BMwpcHitData;

class R3BMwpc0Cal2Hit : public FairTask
{
  public:
    // Default constructor
    R3BMwpc0Cal2Hit();

    // Standard constructor
    explicit R3BMwpc0Cal2Hit(const std::string& name, int iVerbose = 1);

    // Destructor
    ~R3BMwpc0Cal2Hit() override;

    // Method Exec
    void Exec(Option_t* /*option*/) override;

    // Virtual method Reset
    virtual void Reset();

    // Method Init
    InitStatus Init() override;

    // Method ReInit
    InitStatus ReInit() override;

    void SetOnline(bool option = true) { fOnline = option; }

  private:
    // Private method AddHitData
    // Adds a MwpcHitData to the MwpcHitCollection
    R3BMwpcHitData* AddHitData(Double_t x, Double_t y);

    bool fOnline = false; // Don't store data for online

    TClonesArray* fMwpcCalDataCA = nullptr;       //! Array with Cal input data
    std::unique_ptr<TClonesArray> fMwpcHitDataCA; //! Array with Hit output data

  public:
    // Class definition
    ClassDefOverride(R3BMwpc0Cal2Hit, 2);
};
