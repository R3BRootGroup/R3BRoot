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
// -----         R3BMwpc3Mapped2CalPar header file            -----
// -----     Created 09/10/19 by J.L. Rodriguez-Sanchez       -----
// ----------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>

#include <vector>

class R3BMwpc3CalPar;
class TClonesArray;
class TH1F;

// Search of the pedestal of each pad
class R3BMwpc3Mapped2CalPar : public FairTask
{
  public:
    /** Default constructor **/
    R3BMwpc3Mapped2CalPar();

    /** Standard constructor **/
    R3BMwpc3Mapped2CalPar(const char* name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMwpc3Mapped2CalPar() override = default;

    /** Method Init **/
    InitStatus Init() override;

    /** Method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Method FinishTask **/
    void FinishTask() override;

    /** Method ReInit **/
    InitStatus ReInit() override;

    /** Virtual method Search pedestals **/
    virtual void SearchPedestals();

    /** Accessor functions **/
    [[nodiscard]] Int_t GetNumPadsX() const { return fNumPadX; }
    [[nodiscard]] Int_t GetNumPadsY() const { return fNumPadY; }
    [[nodiscard]] Int_t GetNumParametersFit() const { return fNumParams; }
    [[nodiscard]] Int_t GetCalRange_left() const { return fMapHistos_left; }
    [[nodiscard]] Int_t GetCalRange_right() const { return fMapHistos_right; }
    [[nodiscard]] Int_t GetCalRange_bins() const { return fMapHistos_bins; }
    [[nodiscard]] Int_t GetMinStadistics() const { return fMinStadistics; }

    void SetNumPadsX(Int_t numberPadsX) { fNumPadX = numberPadsX; }
    void SetNumPadsY(Int_t numberPadsY) { fNumPadY = numberPadsY; }
    void SetNumParametersFit(Int_t numberParams) { fNumParams = numberParams; }
    void SetCalRange_left(Int_t Histos_left) { fMapHistos_left = Histos_left; }
    void SetCalRange_right(Int_t Histos_right) { fMapHistos_right = Histos_right; }
    void SetCalRange_bins(Int_t Histos_bins) { fMapHistos_bins = Histos_bins; }
    void SetMinStadistics(Int_t minstad) { fMinStadistics = minstad; }

  protected:
    // Number of pads and parameters
    Int_t fNumPadX = 288;
    Int_t fNumPadY = 120;
    Int_t fNumParams = 2;

    // Limits and binning of the histograms
    Int_t fMapHistos_left = 0;
    Int_t fMapHistos_right = 270000;
    Int_t fMapHistos_bins = 27000;

    // Minimum statistics to fit the histograms
    Int_t fMinStadistics = 100;

    R3BMwpc3CalPar* fPad_Par = nullptr;        //! Parameter container
    TClonesArray* fMwpcMappedDataCA = nullptr; //! Array with Mapped-input data
    std::vector<TH1F*> fh_Map_q_pad;           //! One per pad, owned by ROOT

  public:
    ClassDefOverride(R3BMwpc3Mapped2CalPar, 0);
};
