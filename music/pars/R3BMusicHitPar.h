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
// -----          R3BMusicHitPar source file                -----
// -----     Created 24/11/19  by J.L. Rodriguez-Sanchez    -----
// --------------------------------------------------------------

#pragma once

#include <FairParGenericSet.h>

#include <Rtypes.h>
#include <TArrayF.h>
#include <TArrayI.h>

class FairParamList;

class R3BMusicHitPar : public FairParGenericSet
{
  public:
    /** Standard constructor **/
    R3BMusicHitPar(const char* name = "musicHitPar",
                   const char* title = "MUSIC Hit Parameters",
                   const char* context = "MusicHitParContext");

    /** Destructor **/
    ~R3BMusicHitPar() override;

    // Do not allow copy or assignment
    R3BMusicHitPar(const R3BMusicHitPar&) = delete;
    R3BMusicHitPar& operator=(const R3BMusicHitPar&) = delete;

    /** Method to reset all parameters **/
    void clear() override;

    /** Method to store all parameters using FairRuntimeDB **/
    void putParams(FairParamList* list) override;

    /** Method to retrieve all parameters using FairRuntimeDB**/
    Bool_t getParams(FairParamList* list) override;

    /** Method to print values of parameters to the standard output **/
    void printParams() override;

    /** Accessor functions, the anodes are 1-based **/
    [[nodiscard]] Int_t GetNumParZFit() const { return fNumParamsZFit; }
    [[nodiscard]] Int_t GetNumAnodes() const { return fNumAnodes; }
    [[nodiscard]] Int_t GetInUse(Int_t anode) const { return fIn_use->GetAt(anode - 1); }
    [[nodiscard]] Float_t GetAnodePos(Int_t anode) const { return fAnode_pos->GetAt(anode - 1); }
    [[nodiscard]] TArrayF* GetZHitPar() const { return fDetZHitParams; }
    [[nodiscard]] TArrayF* GetAngCorPar() const { return fAngCorParams; }

    void SetNumParZFit(Int_t nbParams) { fNumParamsZFit = nbParams; }
    void SetNumAnodes(Int_t nbAnodes) { fNumAnodes = nbAnodes; }
    void SetInUse(Int_t value, Int_t anode) { fIn_use->AddAt(value, anode - 1); }
    void SetZHitPar(Double_t cc, Int_t ii) { fDetZHitParams->AddAt(static_cast<Float_t>(cc), ii); }
    void SetAngCorPar(Double_t cc, Int_t ii) { fAngCorParams->AddAt(static_cast<Float_t>(cc), ii); }
    void SetAnodePos(Float_t value, Int_t anode) { fAnode_pos->AddAt(value, anode - 1); }

  private:
    // The names, types and order of these members define how the container is stored in
    // the ROOT files. Keep them (or increase the class version) to read the old files.
    TArrayF* fDetZHitParams = nullptr; // Calibration Parameters for charge Z
    TArrayI* fIn_use = nullptr;        // 1: anode ready, 0:otherwise
    TArrayF* fAnode_pos = nullptr;     // Position of each anode along the beam direction
    Int_t fNumAnodes = 8;              // Number of anodes
    Int_t fNumParamsZFit = 2;          // number of hit parameters in the fit for charge Z
    TArrayF* fAngCorParams = nullptr;  // Angular correction: x0, y0 and rotation angle

  public:
    ClassDefOverride(R3BMusicHitPar, 1);
};
