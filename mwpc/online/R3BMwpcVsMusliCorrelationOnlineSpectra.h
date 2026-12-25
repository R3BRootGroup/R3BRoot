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

class TCanvas;
class TClonesArray;
class TH1;
class TH2F;

/**
 * This task reads MWPC and MUSLI data and plots online histograms with their correlations
 */
class R3BMwpcVsMusliCorrelationOnlineSpectra : public FairTask
{
  public:
    /**
     * Default constructor.
     * Creates an instance of the task with default parameters.
     */
    R3BMwpcVsMusliCorrelationOnlineSpectra();

    /**
     * Standard constructor.
     * Creates an instance of the task.
     * @param name a name of the task.
     * @param iVerbose a verbosity level.
     * @param namedet a name of the detector.
     */
    explicit R3BMwpcVsMusliCorrelationOnlineSpectra(const TString& name,
                                                    Int_t iVerbose = 1,
                                                    const TString& namedet = "Mwpc2");

    /**
     * Destructor.
     * Frees the memory used by the object.
     */
    ~R3BMwpcVsMusliCorrelationOnlineSpectra() override = default;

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

  private:
    void CreateHistos();

    TClonesArray* fCalItemsMwpc = nullptr;  //! Array with Mwpc cal items
    TClonesArray* fMapItemsMusli = nullptr; //! Array with Musli mapped items
    TClonesArray* fCalItemsMusli = nullptr; //! Array with Musli cal items

    // check for trigger should be done globally (somewhere else)
    Int_t fNEvents = 0;
    TString fNameDet;

    // Canvases and histograms are owned by ROOT, they are only created if there are data
    TCanvas* cQvsPad = nullptr; //!
    TCanvas* cPosX = nullptr;   //!
    std::vector<TH1*> fHistos;  //! All the histograms

    // Histograms for cal and hit data
    TH2F* fh2_map_QmaxVsPadXdown = nullptr; //!
    TH2F* fh2_map_QmaxVsPadXup = nullptr;   //!
    TH2F* fh2_map_QmaxVsPadY = nullptr;     //!
    TH2F* fh2_map_padxup = nullptr;         //!
    TH2F* fh2_map_padxdown = nullptr;       //!

  public:
    ClassDefOverride(R3BMwpcVsMusliCorrelationOnlineSpectra, 2);
};
