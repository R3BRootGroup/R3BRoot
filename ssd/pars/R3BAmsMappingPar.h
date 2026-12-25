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

// ----------------------------------------------------------------
// -----        R3BAmsMappingPar source file                  -----
// -----    Created 20/01/20  by J.L. Rodriguez-Sanchez       -----
// ----------------------------------------------------------------

#pragma once

#include <FairParGenericSet.h>

#include <Rtypes.h>
#include <TArrayF.h>
#include <TArrayI.h>
#include <TString.h>

class FairParamList;

class R3BAmsMappingPar : public FairParGenericSet
{
  public:
    /** Standard constructor **/
    R3BAmsMappingPar(const TString& name = "amsMappingPar",
                     const TString& title = "AMS Mapping Parameters",
                     const TString& context = "AmsMappingContext");

    /** Destructor **/
    ~R3BAmsMappingPar() override;

    // Do not allow copy or assignment
    R3BAmsMappingPar(const R3BAmsMappingPar&) = delete;
    R3BAmsMappingPar& operator=(const R3BAmsMappingPar&) = delete;

    /** Reset all parameters **/
    void clear() override;

    /** Store all parameters using FairRuntimeDB **/
    void putParams(FairParamList* list) override;

    /** Retrieve all parameters using FairRuntimeDB**/
    Bool_t getParams(FairParamList* list) override;

    /** Print values of parameters to the standard output **/
    void print() override;
    void printParams() override;

    /** Accessor functions, the detectors are 1-based **/
    [[nodiscard]] Int_t GetGeometry() const { return fGeo; }
    [[nodiscard]] Int_t GetNumDets() const { return fNumDet; }
    [[nodiscard]] Int_t GetSam(Int_t det) const { return fSam->GetAt(det - 1); }
    [[nodiscard]] Int_t GetGtb(Int_t det) const { return fGtb->GetAt(det - 1); }
    [[nodiscard]] Int_t GetSiderem(Int_t det) const { return fSiderem->GetAt(det - 1); }
    [[nodiscard]] Float_t GetDist2target(Int_t det) const { return fDistance2target->GetAt(det - 1); }
    [[nodiscard]] Float_t GetAngleTheta(Int_t det) const { return fAngleTheta->GetAt(det - 1); }
    [[nodiscard]] Float_t GetOffsetY(Int_t det) const { return fOffsetY->GetAt(det - 1); }

    void SetGeometry(Int_t geo) { fGeo = geo; }
    void SetNumDets(Int_t numberDet) { fNumDet = numberDet; }
    void SetSam(Int_t value, Int_t det) { fSam->AddAt(value, det - 1); }
    void SetGtb(Int_t value, Int_t det) { fGtb->AddAt(value, det - 1); }
    void SetSiderem(Int_t value, Int_t det) { fSiderem->AddAt(value, det - 1); }
    void SetDist2target(Float_t value, Int_t det) { fDistance2target->AddAt(value, det - 1); }
    void SetAngleTheta(Float_t value, Int_t det) { fAngleTheta->AddAt(value, det - 1); }
    void SetOffsetY(Float_t value, Int_t det) { fOffsetY->AddAt(value, det - 1); }

  private:
    // The names, types and order of these members define how the container is stored in
    // the ROOT files. Keep them (or increase the class version) to read the old files.
    Int_t fGeo = 2020;                   // geometry of the ams detectors per year: 2019, 2020, 202011 or 2021
    Int_t fNumDet = 6;                   // number of ams detectors (from 1 to 6 for 2020 experiments)
    TArrayI* fSam = nullptr;             // sam number (4 or 5)
    TArrayI* fGtb = nullptr;             // gtb number (0 or 1)
    TArrayI* fSiderem = nullptr;         // siderem number (1 or 2)
    TArrayF* fDistance2target = nullptr; // Distance to target
    TArrayF* fAngleTheta = nullptr;      // Angle with respect to beam direction (-45 and 45 degrees)
    TArrayF* fOffsetY = nullptr;         // offset for y (-20, 0 or 20 mm)

  public:
    ClassDefOverride(R3BAmsMappingPar, 1);
};
