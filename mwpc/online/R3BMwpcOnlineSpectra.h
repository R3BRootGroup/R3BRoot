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
// -----                R3BMwpcOnlineSpectra              -----
// -----    Created 29/09/19 by J.L. Rodriguez-Sanchez    -----
// -----           Fill MWPC online histograms            -----
// ------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TString.h>

#include <array>
#include <vector>

class R3BEventHeader;
class TCanvas;
class TClonesArray;
class TH1;
class TH1F;
class TH1I;
class TH2F;
class TH2I;

/**
 * This tasks reads MWPC data and plots online histograms
 */
class R3BMwpcOnlineSpectra : public FairTask
{
  public:
    /**
     * Default constructor.
     * Creates an instance of the task with default parameters.
     */
    R3BMwpcOnlineSpectra();

    /**
     * Standard constructor.
     * Creates an instance of the task.
     * @param name a name of the task.
     * @param iVerbose a verbosity level.
     * @param namedet a name of the detector.
     */
    explicit R3BMwpcOnlineSpectra(const TString& name, Int_t iVerbose = 1, const TString& namedet = "Mwpc0");

    /**
     * Destructor.
     * Frees the memory used by the object.
     */
    ~R3BMwpcOnlineSpectra() override = default;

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
     * Methods to clean histograms.
     */
    virtual void Reset_Histo();

    /**
     * Method for setting the trigger value.
     * @param trigger 1 - physics
     */
    void SetTrigger(int trigger) { fTrigger = trigger; }

    /**
     * Method for setting the range of accepted tpat values.
     */
    void SetTpat(int tpat1, int tpat2)
    {
        fTpat1 = tpat1;
        fTpat2 = tpat2;
    }

  private:
    void CreateMappedHistos();
    void CreateCalHistos();
    void CreateHitHistos();

    /** Checks the trigger and tpat of the event **/
    [[nodiscard]] bool IsGoodEvent() const;

    TClonesArray* fMapItemsMwpc = nullptr; //! Array with mapped items
    TClonesArray* fCalItemsMwpc = nullptr; //! Array with cal items
    TClonesArray* fHitItemsMwpc = nullptr; //! Array with hit items
    R3BEventHeader* fHeader = nullptr;     //! Event header

    ULong64_t fNEvents = 0;
    TString fNameDet;
    int fTrigger = -1;
    int fTpat1 = -1;
    int fTpat2 = -1;

    // Canvases and histograms are owned by ROOT
    std::vector<TCanvas*> fMapCanvas; //!
    std::vector<TCanvas*> fCalCanvas; //!
    std::vector<TCanvas*> fHitCanvas; //!
    std::vector<TH1*> fHistos;        //! All the histograms

    // Histograms for Mapped data, one per plane: Xdown, Xup and Y
    std::array<TH1I*, 3> fh1_mwpc_map_nPads{}; //!
    std::array<TH2I*, 3> fh2_mwpc_map_q{};     //!

    // Histograms for Cal data
    TH1F* fh1_mwpc_calx = nullptr; //!
    TH1F* fh1_mwpc_caly = nullptr; //!
    TH2F* fh2_mwpc_cal = nullptr;  //!
    TH2F* fh2_mwpc_xq = nullptr;   //!
    TH2F* fh2_mwpc_yq = nullptr;   //!

    // Histograms for Hit data
    TH1F* fh1_Xpos = nullptr;  //!
    TH1F* fh1_Ypos = nullptr;  //!
    TH2F* fh2_XYpos = nullptr; //!

  public:
    ClassDefOverride(R3BMwpcOnlineSpectra, 2);
};
