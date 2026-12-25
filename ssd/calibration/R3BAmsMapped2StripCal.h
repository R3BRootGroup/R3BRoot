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

// ----------------------------------------------------------------------
// -----                                                            -----
// -----                     R3BAmsMapped2StripCal                  -----
// -----             Created 29/05/18  by J.L. Rodriguez-Sanchez    -----
// ----------------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TArrayF.h>
#include <TClonesArray.h>
#include <TString.h>

#include <memory>

class R3BAmsStripCalData;
class R3BAmsStripCalPar;

class R3BAmsMapped2StripCal : public FairTask
{
  public:
    /** Default constructor **/
    R3BAmsMapped2StripCal();

    /** Standard constructor **/
    R3BAmsMapped2StripCal(const TString& name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BAmsMapped2StripCal() override;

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

    /** Virtual method Finish **/
    void Finish() override {}

    void SetOnline(Bool_t option) { fOnline = option; }

    /**
     * Method for setting the thresholds: Signal>sigma_strip*fTimesSigma
     */
    void SetThresholdSigma(Double_t th) { fTimesSigma = th; }

  private:
    void SetParameter();

    /** Private method AddCalData **/
    //** Adds a AmsStripCalData to the StripCalCollection
    R3BAmsStripCalData* AddCalData(Int_t detid, Int_t sideid, Int_t stripid, Double_t energy);

    Int_t fNumDets = 0;
    Int_t fNumStrips = 0;
    Int_t fNumStripsS = 0;
    Int_t fNumParams = 0;
    Double_t fTimesSigma = 5.;
    Bool_t fOnline = kFALSE; // Don't store data for online

    const TArrayF* fCalParams = nullptr; //! owned by the parameter container

    R3BAmsStripCalPar* fCal_Par = nullptr;            //! Parameter container
    TClonesArray* fAmsMappedDataCA = nullptr;         //! Array with AMS Mapped input data
    std::unique_ptr<TClonesArray> fAmsStripCalDataCA; //! Array with AMS Cal output data

  public:
    // Class definition
    ClassDefOverride(R3BAmsMapped2StripCal, 2);
};
