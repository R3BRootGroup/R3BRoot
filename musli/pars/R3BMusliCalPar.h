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
#include <TArrayF.h>
#include <TArrayI.h>

class FairParamList;

class R3BMusliCalPar : public FairParGenericSet
{
  public:
    /** Standard constructor **/
    R3BMusliCalPar(const char* name = "musliCalPar",
                   const char* title = "MUSLI Cal Parameters",
                   const char* context = "MusliCalParContext");

    /** Destructor **/
    ~R3BMusliCalPar() override;

    // Do not allow copy or assignment
    R3BMusliCalPar(const R3BMusliCalPar&) = delete;
    R3BMusliCalPar& operator=(const R3BMusliCalPar&) = delete;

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
    [[nodiscard]] Int_t GetNumSignals() const { return fNumSignals; }
    [[nodiscard]] Int_t GetNumGroupsAnodes() const { return fNumGroupsAnodes; }
    [[nodiscard]] Int_t GetNumParamsEneFit() const { return fNumParamsEneFit; }
    [[nodiscard]] Int_t GetNumParamsPosFit() const { return fNumParamsPosFit; }
    [[nodiscard]] Int_t GetNumParamsMulHit() const { return fNumParamsMultHit; }
    [[nodiscard]] Int_t GetMaxMult() const { return fMaxMult; }
    [[nodiscard]] Int_t GetInUse(Int_t signal) const { return fIn_use->GetAt(signal - 1); }
    [[nodiscard]] TArrayF* GetEneCalParams() const { return fEneCalParams; }
    [[nodiscard]] TArrayF* GetPosCalParams() const { return fPosCalParams; }
    [[nodiscard]] TArrayF* GetMultHitCalParams() const { return fMultHitCalParams; }

    void SetNumSignals(Int_t n) { fNumSignals = n; }
    void SetNumGroupsAnodes(Int_t n) { fNumGroupsAnodes = n; }
    void SetNumParamsEneFit(Int_t n) { fNumParamsEneFit = n; }
    void SetNumParamsPosFit(Int_t n) { fNumParamsPosFit = n; }
    void SetNumParamsMultHit(Int_t n) { fNumParamsMultHit = n; }
    void SetMaxMult(Int_t max) { fMaxMult = max; }

    // signal is 1-based and indexpar is 0-based
    void SetInUse(Int_t value, Int_t signal) { fIn_use->AddAt(value, signal - 1); }
    void SetEneParams(Float_t val, Int_t signal, Int_t indexpar)
    {
        fEneCalParams->AddAt(val, (signal - 1) * fNumParamsEneFit + indexpar);
    }
    void SetPosParams(Float_t val, Int_t signal, Int_t indexpar)
    {
        fPosCalParams->AddAt(val, (signal - 1) * fNumParamsPosFit + indexpar);
    }
    void SetMultHitParams(Float_t val, Int_t signal, Int_t indexpar)
    {
        fMultHitCalParams->AddAt(val, (signal - 1) * fNumParamsMultHit + indexpar);
    }

  private:
    // The names, types and order of these members define how the container is stored in
    // the ROOT files. Keep them (or increase the class version) to read the old files.
    TArrayF* fEneCalParams = nullptr;     // Energy calibration parameters for anodes
    TArrayF* fPosCalParams = nullptr;     // Position calibration parameters for anodes
    TArrayF* fMultHitCalParams = nullptr; // Calibration parameters for using multihits
    TArrayI* fIn_use = nullptr;           // 1: anode ready, 0:otherwise
    Int_t fNumSignals = 18;               // number of signals at the Mapped level (group of anodes + Tref + Ttrig)
    Int_t fNumGroupsAnodes = 15;          // number of groups of anodes signals (each of them have energy and time)
    Int_t fNumParamsEneFit = 2;           // number of cal parameters in the fit
    Int_t fNumParamsPosFit = 2;           // number of parameters for position calibration
    Int_t fNumParamsMultHit = 2;          // number of parameters for Multhit Calibration
    Int_t fMaxMult = 20;                  // Max. multiplicity per anode

  public:
    ClassDefOverride(R3BMusliCalPar, 1);
};
