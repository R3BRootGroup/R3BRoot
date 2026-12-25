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

// -----------------------------------------------------------------
// -----                                                       -----
// -----                R3BMusicMapped2Cal                     -----
// -----        Created 24/11/19  by J.L. Rodriguez-Sanchez    -----
// -----------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TArrayF.h>
#include <TClonesArray.h>

#include <memory>

class R3BMusicCalData;
class R3BMusicCalPar;

class R3BMusicMapped2Cal : public FairTask
{
  public:
    /** Default constructor **/
    R3BMusicMapped2Cal();

    /** Standard constructor **/
    R3BMusicMapped2Cal(const char* name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMusicMapped2Cal() override;

    /** Virtual method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method Reset **/
    virtual void Reset();

    void SetParContainers() override;

    // Fair specific
    /** Virtual method Init **/
    InitStatus Init() override;

    /** Virtual method ReInit **/
    InitStatus ReInit() override;

    /** Accessor to select online mode **/
    void SetOnline(Bool_t option) { fOnline = option; }

  private:
    void SetParameters();

    /** Private method AddCalData **/
    //** Adds a MusicCalData to the anodeCalCollection, anodeid is 1-based
    R3BMusicCalData* AddCalData(UShort_t anodeid, Double_t dtime, Double_t energy);

    Int_t fNumAnodes = 8;
    Int_t fNumParams = 3;
    Int_t fNumPosParams = 2;
    Bool_t fOnline = false; // Don't store data for online

    const TArrayF* fCalParams = nullptr; //! owned by the parameter container
    const TArrayF* fPosParams = nullptr; //! owned by the parameter container

    R3BMusicCalPar* fCal_Par = nullptr;            //! Parameter container
    TClonesArray* fMusicMappedDataCA = nullptr;    //! Array with Music Mapped-input data
    std::unique_ptr<TClonesArray> fMusicCalDataCA; //! Array with Music Cal-output data

  public:
    // Class definition
    ClassDefOverride(R3BMusicMapped2Cal, 2);
};
