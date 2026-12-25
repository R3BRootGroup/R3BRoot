/******************************************************************************
 *   Copyright (C) 2020 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2020-2026 Members of R3B Collaboration                     *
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
// -----                R3BMusicMapped2CalPar                  -----
// -----        Created 29/01/20 by J.L. Rodriguez-Sanchez     -----
// -----------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TGraph.h>
#include <TString.h>

#include <memory>
#include <vector>

class R3BMusicCalPar;
class TClonesArray;

class R3BMusicMapped2CalPar : public FairTask
{
  public:
    /** Default constructor **/
    R3BMusicMapped2CalPar();

    /** Standard constructor **/
    R3BMusicMapped2CalPar(const TString& name,
                          Int_t iVerbose = 1,
                          const TString& namedeta = "Mwpc0",
                          const TString& namedetb = "Mwpc2");

    /** Destructor **/
    ~R3BMusicMapped2CalPar() override;

    /** Virtual method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method FinishTask **/
    void FinishTask() override;

    /** Virtual method Init **/
    InitStatus Init() override;

    /** Virtual method ReInit **/
    InitStatus ReInit() override;

    /** Method to set up the position of DetA **/
    void SetPosDetA(Float_t pos) { fPosDetA = pos; }

    /** Method to set up the position of DetB **/
    void SetPosDetB(Float_t pos) { fPosDetB = pos; }

    /** Method to set up the position of Music **/
    void SetPosMusic(Float_t pos) { fPosMusic = pos; }

    /** Method to set up the limits for fit **/
    void SetFitLimits(Int_t left, Int_t right)
    {
        fLimit_left = left;
        fLimit_right = right;
    }

  private:
    Int_t fNumAnodes = 8;
    Int_t fMinStadistics = 500;
    Int_t fNumParams = 3;
    Int_t fNumPosParams = 2;
    Int_t fLimit_left = 10000;
    Int_t fLimit_right = 24000;

    TString fNameDetA;
    TString fNameDetB;
    Float_t fPosDetA = 0.;  // Position in the beam direction in mm
    Float_t fPosDetB = 0.;  // Position in the beam direction in mm
    Float_t fPosMusic = 0.; // Position in the beam direction in mm

    R3BMusicCalPar* fCal_Par = nullptr;         //! Parameter container
    TClonesArray* fMusicMappedDataCA = nullptr; //! Array with Music Mapped-input data
    TClonesArray* fHitItemsDetA = nullptr;      //! Array with hit items
    TClonesArray* fHitItemsDetB = nullptr;      //! Array with hit items

    std::vector<std::unique_ptr<TGraph>> fg_anode; //! Position vs drift time, one per anode

  public:
    // Class definition
    ClassDefOverride(R3BMusicMapped2CalPar, 2);
};
