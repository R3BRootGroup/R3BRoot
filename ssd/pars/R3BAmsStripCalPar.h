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
// -----         R3BAmsStripCalPar source file                  -----
// -----         Created 29/05/18  by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------------

#pragma once

#include <FairParGenericSet.h>

#include <Rtypes.h>
#include <TArrayF.h>

class FairParamList;

class R3BAmsStripCalPar : public FairParGenericSet
{
  public:
    /** Standard constructor **/
    R3BAmsStripCalPar(const char* name = "amsStripCalPar",
                      const char* title = "AMS Strip Parameters",
                      const char* context = "AMSCalParContext");

    /** Destructor **/
    ~R3BAmsStripCalPar() override;

    // Do not allow copy or assignment
    R3BAmsStripCalPar(const R3BAmsStripCalPar&) = delete;
    R3BAmsStripCalPar& operator=(const R3BAmsStripCalPar&) = delete;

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
    [[nodiscard]] Int_t GetNumDets() const { return fNumDets; }
    [[nodiscard]] Int_t GetNumStrips() const { return fNumStrips; }
    [[nodiscard]] Int_t GetNumStripsS() const { return fNumStripsS; }
    [[nodiscard]] Int_t GetNumStripsK() const { return fNumStripsK; }
    [[nodiscard]] Int_t GetNumParametersFit() const { return fNumParamsFit; }
    [[nodiscard]] TArrayF* GetStripCalParams() const { return fStripCalParams; }

    void SetNumDets(Int_t numberDets) { fNumDets = numberDets; }
    void SetNumStrips(Int_t numberStrip) { fNumStrips = numberStrip; }
    void SetNumStripsS(Int_t numberStrip) { fNumStripsS = numberStrip; }
    void SetNumStripsK(Int_t numberStrip) { fNumStripsK = numberStrip; }
    void SetNumParametersFit(Int_t numberParams) { fNumParamsFit = numberParams; }
    void SetStripCalParams(Double_t cc, Int_t ii) { fStripCalParams->AddAt(static_cast<Float_t>(cc), ii); }

  private:
    // The names, types and order of these members define how the container is stored in
    // the ROOT files. Keep them (or increase the class version) to read the old files.
    TArrayF* fStripCalParams = nullptr; // Calibration Parameters of strip
    Int_t fNumDets = 1;                 // number of detectors
    Int_t fNumStrips = 1024;            // number of strips
    Int_t fNumStripsS = 640;            // number of strips S-side
    Int_t fNumStripsK = 384;            // number of strips K-side
    Int_t fNumParamsFit = 3;            // number of cal parameters in the fit, gaus: A_fit & B_fit & C_fit

  public:
    ClassDefOverride(R3BAmsStripCalPar, 1);
};
