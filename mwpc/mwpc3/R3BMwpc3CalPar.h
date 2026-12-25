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
// -----                     R3BMwpc3CalPar                       -----
// -----         Created 7/10/2019 by G. García Jiménez           -----
// --------------------------------------------------------------------

#pragma once

#include <FairParGenericSet.h>

#include <Rtypes.h>
#include <TArrayF.h>

class FairParamList;

class R3BMwpc3CalPar : public FairParGenericSet
{
  public:
    /** Standard constructor **/
    R3BMwpc3CalPar(const char* name = "mwpc3CalPar",
                   const char* title = "Mwpc3 Cal Parameters",
                   const char* context = "Mwpc3CalParContext");

    /** Destructor **/
    ~R3BMwpc3CalPar() override;

    // Do not allow copy or assignment
    R3BMwpc3CalPar(const R3BMwpc3CalPar&) = delete;
    R3BMwpc3CalPar& operator=(const R3BMwpc3CalPar&) = delete;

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
    Int_t fNumPadsX = 288;
    Int_t fNumPadsY = 120;
    Int_t fNumParamsFit = 2;

  public:
    ClassDefOverride(R3BMwpc3CalPar, 1);
};
