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

// --------------------------------------------------------------------
// -----                     R3BMwpc2CalPar                       -----
// -----         Created 7/10/2019 by G. García Jiménez           -----
// --------------------------------------------------------------------

#pragma once

#include <FairParGenericSet.h>

#include <Rtypes.h>
#include <TArrayF.h>

class FairParamList;

class R3BMwpc2CalPar : public FairParGenericSet
{
  public:
    /** Standard constructor **/
    R3BMwpc2CalPar(const char* name = "mwpc2CalPar",
                   const char* title = "Mwpc2 Cal Parameters",
                   const char* context = "Mwpc2CalParContext");

    /** Destructor **/
    ~R3BMwpc2CalPar() override;

    // Do not allow copy or assignment
    R3BMwpc2CalPar(const R3BMwpc2CalPar&) = delete;
    R3BMwpc2CalPar& operator=(const R3BMwpc2CalPar&) = delete;

    /** Method to reset all parameters **/
    void clear() override;

    /** Method to store all parameters using FairRuntimeDB **/
    void putParams(FairParamList* list) override;

    /** Method to retrieve all parameters using FairRuntimeDB**/
    Bool_t getParams(FairParamList* list) override;

    /** Method to print values of parameters to the standard output **/
    void printParams() override;

    /** Accessor functions **/
    [[nodiscard]] Int_t GetNumPadsX() const { return fNumPadsX; }
    [[nodiscard]] Int_t GetNumPadsY() const { return fNumPadsY; }
    [[nodiscard]] Int_t GetNumParametersFit() const { return fNumParamsFit; }
    [[nodiscard]] TArrayF* GetPadCalParams() const { return fPadCalParams; }

    void SetNumPadsX(Int_t numberPadsX) { fNumPadsX = numberPadsX; }
    void SetNumPadsY(Int_t numberPadsY) { fNumPadsY = numberPadsY; }
    void SetNumParametersFit(Int_t numberParams) { fNumParamsFit = numberParams; }
    void SetPadCalParams(Float_t value, Int_t index) { fPadCalParams->AddAt(value, index); }

  private:
    // The names, types and order of these members define how the container is stored in
    // the ROOT files. Keep them (or increase the class version) to read the old files.
    TArrayF* fPadCalParams = nullptr; // (pads in X + pads in Y) x number of parameters
    Int_t fNumPadsX = 128;            // Xdown (1-64) and Xup (65-128)
    Int_t fNumPadsY = 40;
    Int_t fNumParamsFit = 1;

  public:
    ClassDefOverride(R3BMwpc2CalPar, 1);
};
