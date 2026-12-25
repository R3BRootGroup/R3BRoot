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
#include <TArrayD.h>
#include <TClonesArray.h>
#include <cmath>
#include <memory>

class R3BMusliHitData;
class R3BMusliHitPar;
class R3BTGeoPar;

class R3BMusliCal2Hit : public FairTask
{
  public:
    /** Default constructor **/
    R3BMusliCal2Hit();

    /** Standard constructor **/
    R3BMusliCal2Hit(const char* name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMusliCal2Hit() override;

    /** Virtual method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method Reset **/
    virtual void Reset();

    void SetParContainers() override;

    // Fair specific
    /** Virtual method Init **/
    InitStatus Init() override;

    /** Virtual method ReInit **/
    InitStatus ReInit() override;

    /** Accessor to select online mode **/
    void SetOnline(Bool_t option) { fOnline = option; }

    // Mutator to set fExpId manually. It should be globally defined by EventHeader.
    void SetExpId(Int_t exp) { fExpId = exp; }
    void SetDirectBeta(Double_t beta) { fDirectBeta = beta; }
    void SetIdS2(UShort_t id) { fIdS2 = id; }
    void SetIdCaveC(UShort_t id) { fIdCaveC = id; }

  private:
    void SetParameters();

    static Double_t BetaCorr_pol1(Double_t beta, Double_t p0, Double_t p1) { return p0 + p1 * beta; }
    static Double_t BetaCorr_std(Double_t beta, Double_t p0, Double_t p1) { return p0 + p1 * std::pow(beta, -5. / 3.); }
    static Double_t SqrtE2Z(Double_t SqrtE, Double_t p0, Double_t p1, Double_t p2)
    {
        return p0 + p1 * SqrtE + p2 * SqrtE * SqrtE;
    }

    /** Beta of the incoming beam, from the FRS data if they are available **/
    [[nodiscard]] Double_t GetIncomingBeta() const;

    /** Private method AddHitData **/
    //** Adds a MusliHitData to the HitCollection
    R3BMusliHitData* AddHitData(UInt_t type, Double_t energy, Double_t charge, Double_t xpos, Double_t theta);

    Int_t fNumTypes = 4;
    Int_t fNumEcorrBeta = 2;
    Int_t fNumZ = 3;
    Int_t fExpId = 522;           // s522 at 1.2 A.GeV, s509 at 400 A.MeV
    Double_t fDirectBeta = 0.876; // if direct beam from SIS
    UShort_t fIdS2 = 1;
    UShort_t fIdCaveC = 2;        // for beta we want to use the S2 -> Cave C Beta
    Bool_t fFrsSciTofCal = false; // need to know if FrsSciTofCal or FrsData is used
    Bool_t fOnline = false;       // Don't store data for online

    const TArrayD* fEaveVsBetaHitParams = nullptr; //! owned by the parameter container
    const TArrayD* fEcorrBetaHitParams = nullptr;  //! owned by the parameter container
    const TArrayD* fZHitParams = nullptr;          //! owned by the parameter container

    R3BMusliHitPar* fHit_Par = nullptr;            //! Parameter container
    R3BTGeoPar* fMusliGeo_Par = nullptr;           //! Musli geometry
    TClonesArray* fMusliCalDataCA = nullptr;       //! Array with Musli Cal-input data
    TClonesArray* fFrsDataCA = nullptr;            //! Array with Frs input data (for beta)
    std::unique_ptr<TClonesArray> fMusliHitDataCA; //! Array with Musli Hit-output data

  public:
    // Class definition
    ClassDefOverride(R3BMusliCal2Hit, 2);
};
