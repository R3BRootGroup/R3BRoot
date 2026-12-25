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

// -------------------------------------------------------------
// -----                                                   -----
// -----             R3BMusicCal2Hit                       -----
// -----    Created 30/11/19  by J.L. Rodriguez-Sanchez    -----
// -------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TClonesArray.h>

#include <memory>

class R3BMusicHitData;
class R3BMusicHitPar;

class R3BMusicCal2Hit : public FairTask
{
  public:
    /** Default constructor **/
    R3BMusicCal2Hit();

    /** Standard constructor **/
    R3BMusicCal2Hit(const char* name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMusicCal2Hit() override;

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

    /** Method to select online mode **/
    void SetOnline(Bool_t option) { fOnline = option; }

    /** Method for simulation reconstruction **/
    void SetSimulation() { fSim = true; }

  private:
    void SetParameter();

    /** Private method MusicHitData **/
    //** Adds a MusicHitData to the detector
    R3BMusicHitData* AddHitData(Double_t theta, Double_t charge_z, Double_t ene_ave = 0., Double_t good_dt = 0.);

    Int_t fNumAnodes = 8;
    Int_t fNumParams = 2;
    Float_t fZ0 = 0.;
    Float_t fZ1 = 0.;
    Float_t fZ2 = 0.;
    Float_t fx0_point = 0.;
    Float_t fy0_point = 0.;
    Float_t frot_ang = 0.;
    Bool_t fSim = false;
    Bool_t fOnline = false; // Don't store data for online

    R3BMusicHitPar* fCal_Par = nullptr;            //! Parameter container
    TClonesArray* fMusicCalDataCA = nullptr;       //! Array with Music Cal-input data
    std::unique_ptr<TClonesArray> fMusicHitDataCA; //! Array with Music Hit-output data

  public:
    // Class definition
    ClassDefOverride(R3BMusicCal2Hit, 2);
};
