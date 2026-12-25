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

#include <FairTask.h>

#include <Rtypes.h>
#include <TArrayF.h>
#include <TClonesArray.h>
#include <memory>

class R3BEventHeader;
class R3BMusliCalData;
class R3BMusliCalPar;

class R3BMusliMapped2Cal : public FairTask
{
  public:
    /** Default constructor **/
    R3BMusliMapped2Cal();

    /** Standard constructor **/
    R3BMusliMapped2Cal(const char* name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMusliMapped2Cal() override;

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

    /** Window to select the good Tref hit, it switches on the analysis of the multi-hit events.
     *  NOTE: both methods set the same window **/
    void SetLosMusWindow(Double_t min, Double_t max) { SetMultHitWindow(min, max); }
    void SetDTrawMusWindow(Double_t min, Double_t max) { SetMultHitWindow(min, max); }

  private:
    void SetParameters();

    void SetMultHitWindow(Double_t min, Double_t max)
    {
        fWinL = min;
        fWinR = max;
        fUseMultHit = true;
    }

    /** Calibrates one hit and stores it if the energy is positive. The group is 0-based **/
    void CalibrateHit(Int_t group, Double_t dtraw, Double_t eraw);

    /** Private method AddCalData **/
    //** Adds a MusliCalData to the anodeCalCollection
    R3BMusliCalData* AddCalData(UInt_t signal, Double_t dt, Double_t energy);

    Int_t fNumSignals = 18;
    Int_t fNumGroupsAnodes = 15;
    Int_t fNumParamsEneFit = 2;
    Int_t fNumParamsPosFit = 2;
    Int_t fNumParamsMultHit = 2; // lower and upper limits of the drift time
    Int_t fMaxMult = 20;
    Double_t fWinL = 0.;
    Double_t fWinR = 0.;
    Bool_t fUseMultHit = false;
    Bool_t fOnline = false; // Don't store data for online

    const TArrayF* fEneCalParams = nullptr;     //! owned by the parameter container
    const TArrayF* fPosCalParams = nullptr;     //! owned by the parameter container
    const TArrayF* fMultHitCalParams = nullptr; //! owned by the parameter container

    R3BEventHeader* fHeader = nullptr;             //! Event header
    R3BMusliCalPar* fCal_Par = nullptr;            //! Parameter container
    TClonesArray* fMusliMappedDataCA = nullptr;    //! Array with Musli Mapped-input data
    std::unique_ptr<TClonesArray> fMusliCalDataCA; //! Array with Musli Cal-output data

  public:
    // Class definition
    ClassDefOverride(R3BMusliMapped2Cal, 2);
};
