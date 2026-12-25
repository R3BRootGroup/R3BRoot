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

// --------------------------------------------------------------
// -----       R3BAmsCalifaCorrelatedOnlineSpectra             --
// -----    Created 17/02/19  by J.L. Rodriguez-Sanchez        --
// ----- Fill AMS and CALIFA correlations in online histograms --
// --------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TString.h>
#include <TVector3.h>

#include <vector>

class TCanvas;
class TClonesArray;
class TH1;
class TH1F;
class TH2F;

/**
 *  This tasks reads hit data from AMS and califa detectors and plots
 *  online histograms
 */
class R3BAmsCalifaCorrelatedOnlineSpectra : public FairTask
{
  public:
    /**
     * Default constructor.
     * Creates an instance of the task with default parameters.
     */
    R3BAmsCalifaCorrelatedOnlineSpectra();

    /**
     * Standard constructor.
     * Creates an instance of the task.
     * @param name a name of the task.
     * @param iVerbose a verbosity level.
     */
    R3BAmsCalifaCorrelatedOnlineSpectra(const TString& name, Int_t iVerbose = 1);

    /**
     * Destructor.
     * Frees the memory used by the object.
     */
    ~R3BAmsCalifaCorrelatedOnlineSpectra() override = default;

    /**
     * Method for task initialization.
     * This function is called by the framework before
     * the event loop.
     * @return Initialization status. kSUCCESS, kERROR or kFATAL.
     */
    InitStatus Init() override;

    /**
     * Method for event loop implementation.
     * Is called by the framework every time a new event is read.
     * @param option an execution option.
     */
    void Exec(Option_t* /*option*/) override;

    /**
     * A method for finish of processing of an event.
     * Is called by the framework for each event after executing
     * the tasks.
     */
    void FinishEvent() override;

    /**
     * Method for finish of the task execution.
     * Is called by the framework after processing the event loop.
     */
    void FinishTask() override;

    /**
     * Method for setting the number of AMS detectors
     */
    void SetNumDet(Int_t NbDet) { fNbDet = NbDet; }

    void Reset_AMS_CALIFA_Histo();

  private:
    struct AngleEnergy
    {
        Double_t theta = 0.; // degrees
        Double_t energy = 0.;
    };

    void CreateHistos();

    /** Fills the position in LOS and returns the position of the beam **/
    TVector3 FillLosHistos();

    /** Correlations between AMS and one group of petals of CALIFA **/
    void FillCoincidences(const std::vector<AngleEnergy>& amsHits,
                          const std::vector<AngleEnergy>& califaHits,
                          TH2F* angles,
                          TH2F* energies);

    /** Correlation of phi for two hits in different AMS detectors **/
    void FillPhis(const TVector3& hit1, const TVector3& hit2);

    TClonesArray* fHitItemsAms = nullptr;    //! Array with AMS hit items
    TClonesArray* fHitItemsCalifa = nullptr; //! Array with CALIFA hit items
    TClonesArray* fCalItemsLos = nullptr;    //! Array with LOS cal items

    Int_t fNEvents = 0; // Event counter
    Int_t fNbDet = 4;   // Number of AMS detectors

    // Canvases and histograms are owned by ROOT
    TCanvas* cMap1 = nullptr;      //!
    TCanvas* cMap2 = nullptr;      //!
    TCanvas* cAMSangles = nullptr; //!
    TCanvas* cHitone = nullptr;    //!
    TCanvas* cHittwo = nullptr;    //!
    TCanvas* cHitPhis = nullptr;   //!
    TCanvas* cMap1e = nullptr;     //!
    TCanvas* cMap2e = nullptr;     //!
    TCanvas* cLos = nullptr;       //!

    std::vector<TH1*> fHistos; //! All the histograms

    TH2F* fh_Califa_coinc_petal1 = nullptr;      //!
    TH2F* fh_Califa_coinc_petal2 = nullptr;      //!
    TH2F* fh_Califa_coinc_petal1e = nullptr;     //!
    TH2F* fh_Califa_coinc_petal2e = nullptr;     //!
    TH2F* fh_los_pos_MCFD = nullptr;             //!
    TH2F* fh_los_pos_TAMEX = nullptr;            //!
    TH1F* fh_Ams_openangle1 = nullptr;           //!
    TH1F* fh_Ams_openangle2 = nullptr;           //!
    TH2F* fh_ams_theta_phi = nullptr;            //!
    TH2F* fh_ams_thetatop_thetabottom = nullptr; //!
    TH2F* fh_ams_thetaright_thetaleft = nullptr; //!
    TH2F* fh_ams_phis = nullptr;                 //!

  public:
    ClassDefOverride(R3BAmsCalifaCorrelatedOnlineSpectra, 2)
};
