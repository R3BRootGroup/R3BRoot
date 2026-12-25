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
// -----                 R3BMwpc1Mapped2Cal                   -----
// -----        Created 07/10/19 by J.L. Rodriguez-Sanchez    -----
// ----------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TArrayF.h>
#include <TClonesArray.h>

#include <memory>
#include <string>

class R3BMwpc1CalPar;
class R3BMwpcCalData;

// Subtraction of the pedestals
class R3BMwpc1Mapped2Cal : public FairTask
{
  public:
    // Default constructor
    R3BMwpc1Mapped2Cal();

    // Standard constructor
    explicit R3BMwpc1Mapped2Cal(const std::string& name, int iVerbose = 1);

    // Destructor
    ~R3BMwpc1Mapped2Cal() override;

    // Method Exec
    void Exec(Option_t* /*option*/) override;

    // Virtual method Reset
    virtual void Reset();

    void SetParContainers() override;

    // Method Init
    InitStatus Init() override;

    // Method ReInit
    InitStatus ReInit() override;

    void SetOnline(bool option = true) { fOnline = option; }

  private:
    void SetParameter();

    // Private method AddCalData
    R3BMwpcCalData* AddCalData(Int_t plane, Int_t pad, Float_t charge);

    Int_t fNumPadX = 0;
    Int_t fNumPadY = 0;
    Int_t fNumParams = 0;
    bool fOnline = false; // Don't store data for online

    const TArrayF* fCalParams = nullptr;          //! Pedestals, owned by the parameter container
    R3BMwpc1CalPar* fCal_Par = nullptr;           //! Parameter container
    TClonesArray* fMwpcMappedDataCA = nullptr;    //! Array with Mapped input data
    std::unique_ptr<TClonesArray> fMwpcCalDataCA; //! Array with Cal output data

  public:
    // Class definition
    ClassDefOverride(R3BMwpc1Mapped2Cal, 2);
};
