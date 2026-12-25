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

// -----------------------------------------------------------------------
// -----                    R3BMwpc1Cal2Hit header file              -----
// -----                 Created 06/10/19 by J.L. Rodriguez-Sanchez  -----
// -----                  s455 method 17/06/22 by Antia GG           -----
// -----------------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TClonesArray.h>

#include <memory>

class R3BEventHeader;
class R3BMwpcHitData;

class R3BMwpc1Cal2Hit : public FairTask
{
  public:
    /** Default constructor **/
    R3BMwpc1Cal2Hit();

    /** Standard constructor **/
    explicit R3BMwpc1Cal2Hit(const char* name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMwpc1Cal2Hit() override;

    /** Method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method Reset **/
    virtual void Reset();

    /** Method Init **/
    InitStatus Init() override;

    /** Method ReInit **/
    InitStatus ReInit() override;

    void SetOnline(bool option = true) { fOnline = option; }

    // Mutator to set fExpId manually. It should be globally defined by EventHeader.
    void SetExpId(Int_t exp) { fExpId = exp; }

  private:
    /** Private method Experiment s455: two fragments **/
    virtual void S455();
    /** Private method Experiment s467: one fragment **/
    virtual void S467();

    /** Private method AddHitData **/
    // Adds a MwpcHitData to the MwpcHitCollection
    R3BMwpcHitData* AddHitData(Double_t x, Double_t y, Int_t plane = 1);

    bool fOnline = false; // Don't store data for online if it is true
    Int_t fExpId = 0;

    R3BEventHeader* fHeader = nullptr;            //! Event header
    TClonesArray* fMwpcCalDataCA = nullptr;       //! Array with Cal input data
    std::unique_ptr<TClonesArray> fMwpcHitDataCA; //! Array with Hit output data

  public:
    // Class definition
    ClassDefOverride(R3BMwpc1Cal2Hit, 2);
};
