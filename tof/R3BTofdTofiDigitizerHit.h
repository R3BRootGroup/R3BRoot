/******************************************************************************
 *   Copyright (C) 2019 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2019 Members of R3B Collaboration                          *
 *                                                                            *
 *             This software is distributed under the terms of the            *
 *                 GNU General Public Licence (GPL) version 3,                *
 *                    copied verbatim in the file "LICENSE".                  *
 *                                                                            *
 * In applying this license GSI does not waive the privileges and immunities  *
 * granted to it by virtue of its status as an Intergovernmental Organization *
 * or submit itself to any jurisdiction.                                      *
 ******************************************************************************/

// TofdDigitzer 07 aug 2017 created by Alicia Wongel

#ifndef R3BTOFDTOFIDIGITIZERHIT_H
#define R3BTOFDTOFIDIGITIZERHIT_H 1

#include "FairTask.h"
#include "R3BTofdHitData.h"
#include "R3BTofiHitData.h"
#include <map>
#include <string>
#include <vector>
#include "TVector3.h"

class TClonesArray;
class TH1F;
class TH2F;
class TRandom3;

class R3BTofdTofiDigitizerHit : public FairTask
{

  public:
    /** Default constructor **/
    R3BTofdTofiDigitizerHit();

    /** Destructor **/
    ~R3BTofdTofiDigitizerHit();

    /** Virtual method Init **/
    virtual InitStatus Init();

    /** Virtual method Exec **/
    virtual void Exec(Option_t* opt);

    virtual void Finish();
    virtual void Reset();

    /** Setters for sigmas **/
    void SetSigma_y_C(Float_t sigma_y_C) { fsigma_y_C = sigma_y_C; }
    void SetSigma_y_He(Float_t sigma_y_He) { fsigma_y_He = sigma_y_He; }
    void SetSigma_t(Float_t sigma_t) { fsigma_t = sigma_t; }
    void SetSigma_ELoss(Float_t sigma_ELoss) { fsigma_ELoss = sigma_ELoss; }

  protected:
    TClonesArray* fTofdPoints;
    TClonesArray* fTofiPoints;
    TClonesArray* fMCTrack;
    TClonesArray* fTofdHits;
     
    TRandom3* fRnd;
//    TH1F* fHist1;
//    TH1F* fHist2;
//    TH1F* fHist3;

    Float_t fsigma_y_C, fsigma_y_He;
    Float_t fsigma_t;
    Float_t fsigma_ELoss;
						
    // detector parameter
    
    Int_t number_layers = 2;
    Int_t number_paddles = 44; // per layer
    Float_t paddle_width = 2.70000;
    Float_t paddle_thickness = 0.50000;
    Float_t air_gap_paddles = 0.04;
    Float_t air_gap_layer = 5.;

    Float_t detector_width = number_paddles * paddle_width + (number_paddles - 1) * air_gap_paddles + paddle_width;
    Float_t detector_thickness = (number_layers - 1) * air_gap_layer + number_layers * paddle_thickness;
      
    Int_t number_layers_tofi = 1;
    Int_t number_paddles_tofi = 24; // per layer
    Float_t paddle_width_tofi = 0.50000;
    Float_t paddle_thickness_tofi = 0.50000;
    Float_t air_gap_paddles_tofi = 0.04;
    Float_t air_gap_layer_tofi = 5.0;
    Float_t gap_center_layer_tofi = 5.8;

    Float_t detector_width_tofi = number_paddles_tofi * paddle_width_tofi + (number_paddles_tofi - 1) * air_gap_paddles_tofi + gap_center_layer_tofi;
    Float_t detector_thickness_tofi = (number_layers_tofi - 1) * air_gap_layer_tofi + number_layers_tofi * paddle_thickness_tofi;

    ClassDef(R3BTofdTofiDigitizerHit, 1);
};

#endif
