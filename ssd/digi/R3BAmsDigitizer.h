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

// -------------------------------------------------------------------
// -----                     R3BAmsDigitizer                     -----
// -----           Created 09/09/22 by J.L. Rodriguez-Sanchez    -----
// -------------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TClonesArray.h>

#include <memory>

class R3BAmsStripCalData;

class R3BAmsDigitizer : public FairTask
{
  public:
    /** Standard constructor **/
    R3BAmsDigitizer();

    /** Destructor **/
    ~R3BAmsDigitizer() override;

    /** Virtual method Init **/
    InitStatus Init() override;

    /** Virtual method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method Reset **/
    virtual void Reset();

  private:
    /** Private method AddCal
     **
     ** Adds a R3BAmsStripCalData data
     **/
    R3BAmsStripCalData* AddCal(Int_t detid, Int_t sideid, Int_t stripid, Double_t energy);

    TClonesArray* fPointData = nullptr;     //! Array with Point input data
    std::unique_ptr<TClonesArray> fCalData; //! Array with Cal output data

  public:
    ClassDefOverride(R3BAmsDigitizer, 2);
};
