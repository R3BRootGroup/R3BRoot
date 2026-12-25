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

// ------------------------------------------------------------------
// -----             R3BMusicCalPar source file                 -----
// -----         Created 24/11/19  by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------------

#pragma once

#include <FairParGenericSet.h>

#include <Rtypes.h>
#include <TArrayF.h>
#include <TArrayI.h>

class FairParamList;

class R3BMusicCalPar : public FairParGenericSet
{
  public:
    /** Standard constructor **/
    R3BMusicCalPar(const char* name = "musicCalPar",
                   const char* title = "MUSIC Cal Parameters",
                   const char* context = "MusicCalParContext");

    /** Destructor **/
    ~R3BMusicCalPar() override;

    // Do not allow copy or assignment
    R3BMusicCalPar(const R3BMusicCalPar&) = delete;
    R3BMusicCalPar& operator=(const R3BMusicCalPar&) = delete;

    /** Method to reset all parameters **/
    void clear() override;

    /** Method to store all parameters using FairRuntimeDB **/
    void putParams(FairParamList* list) override;

    /** Method to retrieve all parameters using FairRuntimeDB**/
    Bool_t getParams(FairParamList* list) override;

    /** Method to print values of parameters to the standard output **/
    void printParams() override;

    /** Accessor functions **/
    [[nodiscard]] Int_t GetNumAnodes() const { return fNumAnodes; }
    [[nodiscard]] Int_t GetNumParamsEFit() const { return fNumParamsEFit; }
    [[nodiscard]] Int_t GetNumParamsPosFit() const { return fNumParamsPosFit; }
    [[nodiscard]] Int_t GetInUse(Int_t anode) const { return fIn_use->GetAt(anode - 1); } // 1-based
    [[nodiscard]] TArrayF* GetAnodeCalParams() const { return fAnodeCalParams; }
    [[nodiscard]] TArrayF* GetPosParams() const { return fPosParams; }

    void SetNumAnodes(Int_t numberAnodes) { fNumAnodes = numberAnodes; }
    void SetNumParamsEFit(Int_t numberParams) { fNumParamsEFit = numberParams; }
    void SetNumParamsPosFit(Int_t numberParams) { fNumParamsPosFit = numberParams; }
    void SetInUse(Int_t value, Int_t anode) { fIn_use->AddAt(value, anode - 1); } // 1-based
    void SetAnodeCalParams(Float_t cc, Int_t ii) { fAnodeCalParams->AddAt(cc, ii); }
    void SetPosParams(Float_t cc, Int_t ii) { fPosParams->AddAt(cc, ii); }

  private:
    // The names, types and order of these members define how the container is stored in
    // the ROOT files. Keep them (or increase the class version) to read the old files.
    TArrayF* fAnodeCalParams = nullptr; // Energy calibration parameters for anodes
    TArrayF* fPosParams = nullptr;      // Position calibration parameters for anodes
    TArrayI* fIn_use = nullptr;         // 1: anode ready, 0:otherwise
    Int_t fNumAnodes = 8;               // number of anodes
    Int_t fNumParamsEFit = 3;           // number of cal parameters in the fit, gaus: A_fit & B_fit & C_fit
    Int_t fNumParamsPosFit = 2;         // number of parameters for position calibration

  public:
    ClassDefOverride(R3BMusicCalPar, 1);
};
