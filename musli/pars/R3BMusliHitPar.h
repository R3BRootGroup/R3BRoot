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

#include <FairParGenericSet.h>

#include <Rtypes.h>
#include <TArrayD.h>

class FairParamList;

class R3BMusliHitPar : public FairParGenericSet
{
  public:
    /** Standard constructor **/
    R3BMusliHitPar(const char* name = "musliHitPar",
                   const char* title = "MUSLI Hit Parameters",
                   const char* context = "MusliHitParContext");

    /** Destructor **/
    ~R3BMusliHitPar() override;

    // Do not allow copy or assignment
    R3BMusliHitPar(const R3BMusliHitPar&) = delete;
    R3BMusliHitPar& operator=(const R3BMusliHitPar&) = delete;

    /** Method to reset all parameters **/
    void clear() override;

    /** Method to store all parameters using FairRuntimeDB **/
    void putParams(FairParamList* list) override;

    /** Method to retrieve all parameters using FairRuntimeDB**/
    Bool_t getParams(FairParamList* list) override;

    /** Method to print values of parameters to the standard output **/
    void print() override;
    void printParams() override;

    /** Accessor functions **/
    [[nodiscard]] Int_t GetNumGroupsAnodes() const { return fNumGroups; }
    [[nodiscard]] Int_t GetNumTypes() const { return fNumTypes; }
    [[nodiscard]] Int_t GetMaxMult() const { return fMaxMult; }
    [[nodiscard]] Int_t GetNumParamsEcorrBetaFit() const { return fNumParamsEcorrBetaFit; }
    [[nodiscard]] Int_t GetNumParamsZFit() const { return fNumParamsZFit; }
    [[nodiscard]] TArrayD* GetEaveVsBetaHitParams() const { return fEaveVsBetaHitParams; }
    [[nodiscard]] TArrayD* GetEcorrBetaHitParams() const { return fEcorrBetaHitParams; }
    [[nodiscard]] TArrayD* GetZHitParams() const { return fZHitParams; }

    void SetNumGroupsAnodes(Int_t n) { fNumGroups = n; }
    void SetNumTypes(Int_t n) { fNumTypes = n; }
    void SetMaxMult(Int_t max) { fMaxMult = max; }
    void SetNumParamsEcorrBetaFit(Int_t n) { fNumParamsEcorrBetaFit = n; }
    void SetNumParamsZFit(Int_t n) { fNumParamsZFit = n; }

    // type and deg are 1-based
    void SetEaveVsBetaHitParams(Double_t val, Int_t type) { fEaveVsBetaHitParams->AddAt(val, type - 1); }
    void SetEcorrBetaHitParams(Double_t val, Int_t type, Int_t deg)
    {
        fEcorrBetaHitParams->AddAt(val, (type - 1) * fNumParamsEcorrBetaFit + deg - 1);
    }
    void SetZHitParams(Double_t val, Int_t type, Int_t deg)
    {
        fZHitParams->AddAt(val, (type - 1) * fNumParamsZFit + deg - 1);
    }

  private:
    // The names, types and order of these members define how the container is stored in
    // the ROOT files. Keep them (or increase the class version) to read the old files.
    Int_t fNumGroups = 15;            // number of anodes groups at CAL level
    Int_t fNumTypes = 4;              // number of types (1 type per group of anodes)
    Int_t fMaxMult = 20;              // maximum number of hits per group of anodes
    Int_t fNumParamsEcorrBetaFit = 2; // number of parameters of the beta correction
    Int_t fNumParamsZFit = 3;         // number of parameters of the Z vs sqrt(E) fit

    TArrayD* fEaveVsBetaHitParams = nullptr;
    TArrayD* fEcorrBetaHitParams = nullptr;
    TArrayD* fZHitParams = nullptr;

  public:
    ClassDefOverride(R3BMusliHitPar, 1);
};
