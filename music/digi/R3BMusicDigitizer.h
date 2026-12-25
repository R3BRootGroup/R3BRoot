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
// -----            R3BMusicDigitizer source file             -----
// -----          Created 18/10/21 by JL Rodriguez            -----
// ----------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TClonesArray.h>
#include <TString.h>

#include <memory>

class R3BMusicCalData;

class R3BMusicDigitizer : public FairTask
{
  public:
    /** Default constructor **/
    R3BMusicDigitizer();

    /** Standard constructor **/
    R3BMusicDigitizer(const TString& name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMusicDigitizer() override;

    /** Method Init **/
    InitStatus Init() override;

    /** Method ReInit **/
    InitStatus ReInit() override;

    /** Method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Method Reset **/
    void Reset();

    /** Setter position resolution **/
    void SetPosResolution(double sig) { fSigmaX = sig; }

  private:
    // Add a MusicCalData to the HitCollection
    R3BMusicCalData* AddHitData(int anodeId, double pos, double energy);

    TString fDetName;      // Name of the detector
    double fSigmaX = 0.03; // Position resolution in mm

    TClonesArray* fMCTrack = nullptr;        //! Array with the MC tracks
    TClonesArray* fMusicPoints = nullptr;    //! Array with Point input data
    std::unique_ptr<TClonesArray> fMusicCal; //! Array with Cal output data

  public:
    // Class definition
    ClassDefOverride(R3BMusicDigitizer, 2);
};
