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

// -------------------------------------------------------------------------
// -----         R3BAmsMapped2StripCalPar source file                  -----
// -----             Created 29/05/18  by J.L. Rodriguez-Sanchez       -----
// -------------------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TString.h>

#include <vector>

class R3BAmsMappingPar;
class R3BAmsStripCalPar;
class TClonesArray;
class TH1F;

// Search of the pedestal of each strip
class R3BAmsMapped2StripCalPar : public FairTask
{
  public:
    /** Default constructor **/
    R3BAmsMapped2StripCalPar();

    /** Standard constructor **/
    R3BAmsMapped2StripCalPar(const TString& name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BAmsMapped2StripCalPar() override = default;

    /** Virtual method Init **/
    InitStatus Init() override;

    /** Virtual method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method FinishEvent **/
    void FinishEvent() override {}

    /** Virtual method FinishTask **/
    void FinishTask() override;

    /** Virtual method Reset **/
    virtual void Reset() {}

    /** Virtual method ReInit **/
    InitStatus ReInit() override;

    /** Virtual method Search pedestals **/
    virtual void SearchPedestals();

    /** Virtual method to print parameters **/
    virtual void PrintParamsDaq();

    /** Virtual method SetParContainers **/
    void SetParContainers() override;

    void SetPrintParamsDaq(Bool_t print) { fPrint = print; }

    /** Accessor functions **/
    [[nodiscard]] Int_t GetNumDetectors() const { return fNumDets; }
    [[nodiscard]] Int_t GetNumStrips() const { return fNumStrips; }
    [[nodiscard]] Int_t GetNumStripsS() const { return fNumStripsS; }
    [[nodiscard]] Int_t GetNumStripsK() const { return fNumStripsK; }
    [[nodiscard]] Int_t GetCalRange_left() const { return fMapHistos_left; }
    [[nodiscard]] Int_t GetCalRange_right() const { return fMapHistos_right; }
    [[nodiscard]] Int_t GetCalRange_bins() const { return fMapHistos_bins; }
    [[nodiscard]] Double_t GetSigma() const { return fSigma; }
    [[nodiscard]] Double_t GetMean() const { return fMean; }
    [[nodiscard]] Int_t GetMinStadistics() const { return fMinStadistics; }
    [[nodiscard]] Double_t GetMaxSigma() const { return fMaxSigma; }

    void SetNumDetectors(Int_t numberDet) { fNumDets = numberDet; }
    void SetNumStrips(Int_t numberStrip) { fNumStrips = numberStrip; }
    void SetNumStripsS(Int_t numberStrip) { fNumStripsS = numberStrip; }
    void SetNumStripsK(Int_t numberStrip) { fNumStripsK = numberStrip; }
    void SetCalRange_left(Int_t Histos_left) { fMapHistos_left = Histos_left; }
    void SetCalRange_right(Int_t Histos_right) { fMapHistos_right = Histos_right; }
    void SetCalRange_bins(Int_t Histos_bins) { fMapHistos_bins = Histos_bins; }
    void SetSigma(Double_t sigma) { fSigma = sigma; }
    void SetMean(Double_t mean) { fMean = mean; }
    void SetMinStadistics(Int_t minstad) { fMinStadistics = minstad; }
    void SetMaxSigma(Double_t sigma) { fMaxSigma = sigma; }

  protected:
    void SetParameter();

    struct Pedestal
    {
        Double_t mean = 0.;
        Double_t sigma = 0.;
    };

    // Number of histograms, limits and binning
    Int_t fNumDets = 6;
    Int_t fNumStrips = 1024;
    Int_t fNumStripsS = 640;
    Int_t fNumStripsK = 384;
    Int_t fMapHistos_left = 0;
    Int_t fMapHistos_right = 4000;
    Int_t fMapHistos_bins = 4000;
    Double_t fMaxSigma = 5.; // Maximum sigma to mark dead strips, pedestal -1

    // Minimum statistics and parameters
    Int_t fMinStadistics = 1000;
    Double_t fSigma = 0.;
    Double_t fMean = 0.;
    Bool_t fPrint = kFALSE;

    R3BAmsMappingPar* fMap_Par = nullptr;     //! Parameter container with mapping
    R3BAmsStripCalPar* fStrip_Par = nullptr;  //! Parameter container
    TClonesArray* fAmsMappedDataCA = nullptr; //! Array with AMS Mapped input data

    std::vector<TH1F*> fh_Map_energy_strip; //! One per strip, owned by ROOT
    std::vector<Pedestal> fPedestals;       //! One per strip, zero for the strips that are not fitted

  public:
    ClassDefOverride(R3BAmsMapped2StripCalPar, 2);
};
