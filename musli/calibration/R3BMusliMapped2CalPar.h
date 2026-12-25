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

#include <FairTask.h>

#include <Rtypes.h>
#include <TString.h>
#include <vector>

class TClonesArray;
class TH2D;
class R3BMusliCalPar;
class R3BTGeoPar;

class R3BMusliMapped2CalPar : public FairTask
{
  public:
    /** Default constructor **/
    R3BMusliMapped2CalPar();

    /** Standard constructor **/
    R3BMusliMapped2CalPar(const TString& name,
                          Int_t iVerbose = 1,
                          const TString& namedeta = "Mwpc1",
                          const TString& namedetb = "Mwpc0");

    /** Destructor **/
    ~R3BMusliMapped2CalPar() override = default;

    /** Virtual method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method FinishTask **/
    void FinishTask() override;

    void SetParContainers() override;

    /** Virtual method Init **/
    InitStatus Init() override;

    /** Virtual method ReInit **/
    InitStatus ReInit() override;

    /** Method to set up the limits for fit **/
    void SetFitLimits(Int_t min, Int_t max)
    {
        fLim_DTrawMin = min;
        fLim_DTrawMax = max;
    }

    void SetNumSignals(Int_t n) { fNumSignals = n; }
    void SetNumGroupsAnodes(Int_t n) { fNumGroupsAnodes = n; }
    void SetMaxMult(Int_t n) { fMaxMult = n; }
    void SetMinStatistics(Int_t n) { fMinStatistics = n; }
    void SetNumParamsEneFit(Int_t n) { fNumParamsEneFit = n; }
    void SetNumParamsPosFit(Int_t n) { fNumParamsPosFit = n; }

    /** Position calibration: fits X (extrapolated from the MWPCs) vs raw drift time **/
    virtual void CalculatePosCalPar();

  private:
    Int_t fNumSignals = 18;
    Int_t fNumGroupsAnodes = 15;
    Int_t fMaxMult = 20;
    Int_t fMinStatistics = 1000;
    Int_t fNumParamsEneFit = 2;
    Int_t fNumParamsPosFit = 2;
    Int_t fLim_DTrawMin = 0;
    Int_t fLim_DTrawMax = 24000;

    TString fNameDetA;
    TString fNameDetB;

    R3BMusliCalPar* fCal_Par = nullptr;         //! Parameter container
    R3BTGeoPar* fMusliGeo_Par = nullptr;        //! Musli geometry
    R3BTGeoPar* fMwAGeo_Par = nullptr;          //! Geometry of the first Mwpc
    R3BTGeoPar* fMwBGeo_Par = nullptr;          //! Geometry of the second Mwpc
    TClonesArray* fMusliMappedDataCA = nullptr; //! Array with Musli Mapped-input data
    TClonesArray* fMwAHitDataCA = nullptr;      //! Array with the hits of the first Mwpc
    TClonesArray* fMwBHitDataCA = nullptr;      //! Array with the hits of the second Mwpc

    std::vector<TH2D*> fh2_XvsDT; //! One per group of anodes, owned by ROOT

  public:
    // Class definition
    ClassDefOverride(R3BMusliMapped2CalPar, 2);
};
