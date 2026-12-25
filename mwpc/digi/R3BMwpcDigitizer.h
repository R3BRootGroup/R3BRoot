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

// --------------------------------------------------------------
// -----          R3BMwpcDigitizer header file              -----
// -----       Created 03/11/19 by JL Rodriguez             -----
// --------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TClonesArray.h>
#include <TRotation.h>
#include <TString.h>
#include <TVector3.h>

#include <memory>

class R3BMwpcHitData;
class R3BTGeoPar;

class R3BMwpcDigitizer : public FairTask
{
  public:
    /** Default constructor **/
    R3BMwpcDigitizer();

    /** Standard constructor **/
    explicit R3BMwpcDigitizer(const TString& name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMwpcDigitizer() override;

    /** Method Init **/
    InitStatus Init() override;

    /** Method ReInit **/
    InitStatus ReInit() override;

    /** Method Exec **/
    void Exec(Option_t* /*option*/) override;

    // Fair specific
    void SetParContainers() override;

    virtual void Reset();

    /** Setters for sigmas (mm).
     *  NOTE: these values are replaced in Init by the ones of the geometry parameters **/
    void SetSigma_x(Float_t sigma_x) { fsigma_x = sigma_x; }
    void SetSigma_y(Float_t sigma_y) { fsigma_y = sigma_y; }

  private:
    void SetParameter();

    /** Private method AddHitData **/
    R3BMwpcHitData* AddHitData(Double_t x, Double_t y);

    TString fDetName; // Name of the detector: Mwpc0, Mwpc1, ...
    Float_t fsigma_x = 0.125;
    Float_t fsigma_y = 0.25;
    TVector3 fTrans;
    TRotation fRot;

    R3BTGeoPar* fMwpcGeoPar = nullptr;       //! Geometry parameters
    TClonesArray* fMCTrack = nullptr;        //! Array with the MC tracks
    TClonesArray* fMwpcPoints = nullptr;     //! Array with Point input data
    std::unique_ptr<TClonesArray> fMwpcHits; //! Array with Hit output data

  public:
    // Class definition
    ClassDefOverride(R3BMwpcDigitizer, 2);
};
