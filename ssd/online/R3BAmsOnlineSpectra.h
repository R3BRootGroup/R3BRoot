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

// ------------------------------------------------------------
// -----                  R3BAmsOnlineSpectra             -----
// -----    Created 22/07/18  by J.L. Rodriguez-Sanchez   -----
// -----           Fill AMS online histograms             -----
// ------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TString.h>

#include <array>
#include <vector>

class R3BAmsMappingPar;
class TCanvas;
class TClonesArray;
class TH1;
class TH1F;
class TH2F;

/**
 * This tasks reads AMS data and plots online histograms
 */
class R3BAmsOnlineSpectra : public FairTask
{
  public:
    /**
     * Default constructor.
     * Creates an instance of the task with default parameters.
     */
    R3BAmsOnlineSpectra();

    /**
     * Standard constructor.
     * Creates an instance of the task.
     * @param name a name of the task.
     * @param iVerbose a verbosity level.
     */
    R3BAmsOnlineSpectra(const TString& name, Int_t iVerbose = 1);

    /**
     * Destructor.
     * Frees the memory used by the object.
     */
    ~R3BAmsOnlineSpectra() override = default;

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

    /** Virtual method SetParContainers **/
    void SetParContainers() override;

    /**
     * Method to reset histograms
     */
    void Reset_AMS_Histo();

  private:
    void SetParameter();

    void CreateCanvases();
    void CreateMappedHistos();
    void CreateCalHistos();
    void CreateHitHistos();
    void CreateCorrelationHistos();

    void FillMappedHistos();
    void FillCalHistos();
    void FillHitHistos();

    /** Only for the experiment s455: two layers of detectors at each side of the beam **/
    [[nodiscard]] bool HasTwoLayers() const { return fNbDet == 6; }

    TClonesArray* fMappedItemsAms = nullptr; //! Array with mapped items
    TClonesArray* fCalItemsAms = nullptr;    //! Array with cal items
    TClonesArray* fHitItemsAms = nullptr;    //! Array with hit items

    R3BAmsMappingPar* fMap_Par = nullptr; //! Container with mapping parameters

    Int_t fNEvents = 0; // Event counter
    Int_t fNbDet = 6;   // Number of AMS detectors

    // Canvases and histograms are owned by ROOT
    TCanvas* cMap = nullptr;          //!
    TCanvas* cCalL = nullptr;         //!
    TCanvas* cCalR = nullptr;         //!
    std::vector<TCanvas*> cHit;       //! one per detector
    TCanvas* cHitAngles = nullptr;    //!
    TCanvas* cHitEnergyCor = nullptr; //!
    TCanvas* cHitThetaCor = nullptr;  //!
    TCanvas* cHitPhiCor = nullptr;    //!

    std::vector<TH1*> fHistos; //! All the histograms

    std::vector<TH2F*> fh_Ams_energy_allStrips;       //! one per detector
    std::vector<TH2F*> fh_Ams_energy_allCalStrips;    //! two per detector: S-side and K-side
    std::vector<TH2F*> fh_Ams_hit_Pos;                //! one per detector
    std::vector<TH2F*> fh_Ams_hit_E;                  //! one per detector
    std::vector<TH2F*> fh_Ams_hit_E_theta;            //! one per detector
    std::vector<std::array<TH1F*, 2>> fh_Ams_hit_Mul; //! one per detector and side
    std::array<TH2F*, 2> fh2_ams_theta_phi{};         //! layers: inner and outer
    std::array<TH2F*, 2> fh2_ams_e1_e2{};             //! right and left
    std::array<TH2F*, 4> fh2_ams_theta1_theta2{};     //! up-right, up-left, down-right and down-left
    std::array<TH2F*, 2> fh2_ams_phi1_phi2{};         //! right and left

  public:
    ClassDefOverride(R3BAmsOnlineSpectra, 2)
};
