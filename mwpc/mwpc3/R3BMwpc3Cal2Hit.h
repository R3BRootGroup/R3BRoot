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

//----------------------------------------------------------------------
//-----                        R3BMwpc3Cal2Hit                     -----
//-----             Created 14/10/19 by G. García Jiménez          -----
//-----    by modifying J.L. Rodriguez-Sanchez classes for MWPC3   -----
//-----               s455 method 17/06/22 by Antia GG             -----
//----------------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TClonesArray.h>

#include <memory>
#include <vector>

class R3BEventHeader;
class R3BMwpcHitData;

class R3BMwpc3Cal2Hit : public FairTask
{
  public:
    /** Default Constructor **/
    R3BMwpc3Cal2Hit();

    /** Standard constructor **/
    explicit R3BMwpc3Cal2Hit(const char* name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BMwpc3Cal2Hit() override;

    /** Method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method Reset **/
    virtual void Reset();

    /** Method Init **/
    InitStatus Init() override;

    /** Method ReInit **/
    InitStatus ReInit() override;

    void SetOnline(bool option = true) { fOnline = option; }

    // Mutator to set fExpId manually. It should be globally defined by EventHeader.
    void SetExpId(Int_t exp) { fExpId = exp; }

  private:
    /** Private method Experiment s455: two fragments **/
    virtual void S455();
    /** Private method Experiment s467: one fragment **/
    virtual void S467();

    /** Identifies clusters and matches the good hits using the tofwall information **/
    void ReconstructHitWithTofWallMatching();

    /** Adds the hits matched in position with the tofwall **/
    void TofWallMatching(const std::vector<double>& twx,
                         const std::vector<double>& twy,
                         const std::vector<double>& mwpcx,
                         const std::vector<double>& mwpcy);

    /** Private method AddHitData **/
    // Adds a MwpcHitData to the MwpcHitCollection
    R3BMwpcHitData* AddHitData(Double_t x, Double_t y);

    bool fOnline = false;          // Don't store data for online
    bool fTofWallMatching = false; // boolean to know if position matching with the tofwall is required
    Int_t fExpId = 0;

    R3BEventHeader* fHeader = nullptr;            //! Event header
    TClonesArray* fMwpcCalDataCA = nullptr;       //! Array with Cal input data
    TClonesArray* fTofWallHitDataCA = nullptr;    //! Array with tofwall Hit input data
    std::unique_ptr<TClonesArray> fMwpcHitDataCA; //! Array with Hit output data

  public:
    // Class definition
    ClassDefOverride(R3BMwpc3Cal2Hit, 2);
};
