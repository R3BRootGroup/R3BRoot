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
// -----                R3BMusicOnlineSpectra             -----
// -----    Created 06/10/19  by J.L. Rodriguez-Sanchez   -----
// -----           Fill MusIC online histograms           -----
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
class TH2F;

/**
 * This tasks reads MusIC data and plots online histograms
 */
class R3BMusicOnlineSpectra : public FairTask
{
  public:
    /**
     * Default constructor.
     * Creates an instance of the task with default parameters.
     */
    R3BMusicOnlineSpectra();

    /**
     * Standard constructor.
     * Creates an instance of the task.
     * @param name a name of the task.
     * @param iVerbose a verbosity level.
     */
    R3BMusicOnlineSpectra(const TString& name, Int_t iVerbose = 1);

    /**
     * Destructor.
     * Frees the memory used by the object.
     */
    ~R3BMusicOnlineSpectra() override = default;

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

    /** If it is not set, the ExpId of the event header is used **/
    void SetExpId(Int_t exp) { fExpId = exp; }

  private:
    void CreateMappedHistos();
    void CreateCalHistos();
    void CreateHitHistos();

    void FillMappedHistos();
    void FillCalHistos();
    void FillHitHistos();

    /** Draws the histogram and adds it to the list of histograms to be reset **/
    void AddHist(TCanvas* canvas, Int_t pad, TH1* hist, const char* xTitle, const char* yTitle);

    TClonesArray* fMappedItemsMus = nullptr; //! Array with mapped items
    TClonesArray* fCalItemsMus = nullptr;    //! Array with cal items
    TClonesArray* fHitItemsMus = nullptr;    //! Array with hit items

    R3BEventHeader* fHeader = nullptr; //! Event header
    Int_t fNEvents = 0;                // Event counter
    Int_t fExpId = 0;
    Int_t fERange = 8192;
    Int_t fZRange = 40;

    // Canvases and histograms are owned by ROOT
    TCanvas* cMusMap_E = nullptr;              //!
    TCanvas* cMusMap_EvsDT = nullptr;          //!
    TCanvas* cMusMap_DT = nullptr;             //!
    TCanvas* cMusMap_DTvsDT = nullptr;         //!
    TCanvas* cMusMap_ESum = nullptr;           //!
    TCanvas* cMusMap_ESum1 = nullptr;          //!
    TCanvas* cMusMap_ESum2 = nullptr;          //!
    TCanvas* cMusMap_ESum_vs_diffDT = nullptr; //!
    TCanvas* cMus_EsumvsDT = nullptr;          //!
    TCanvas* cMus_Mult = nullptr;              //!
    TCanvas* cMus_Multhit = nullptr;           //!
    TCanvas* cMus_TRef_TTrigger = nullptr;     //!
    TCanvas* cMusCal_Pos = nullptr;            //!
    TCanvas* cMus_Z = nullptr;                 //!
    TCanvas* cMus_theta = nullptr;             //!
    TCanvas* cMus_zvstheta = nullptr;          //!

    std::vector<TH1*> fHistos; //! All the histograms

    // Histograms for Mapped data
    TH1F* fh1_Musmap_mult = nullptr;              //!
    TH2F* fh2_Musmap_multhit = nullptr;           //!
    TH1F* fh1_Mus_treftrigger = nullptr;          //!
    std::vector<TH1F*> fh1_Musmap_E;              //! one per anode
    std::vector<TH1F*> fh1_Musmap_DT;             //! one per anode
    std::vector<TH2F*> fh2_Mus_EneRawVsDriftTime; //! one per anode
    std::vector<TH2F*> fh2_Mus_DTvsDT;            //! one per pair of consecutive anodes
    std::array<TH1F*, 3> fh1_Mus_ESum{};          //! first half of the anodes, second half, and all
    TH2F* fh2_Mus_ESum = nullptr;                 //!
    TH2F* fh2_Mus_ESum_vs_DT = nullptr;           //!
    TH2F* fh2_Mus_ESum_vs_diffDT = nullptr;       //!

    // Histograms for Cal data
    std::vector<TH1F*> fh1_Muscal_Pos; //! one per anode

    // Histograms for Hit data
    TH1F* fh1_Mushit_z = nullptr;        //!
    TH1F* fh1_Mushit_theta = nullptr;    //!
    TH2F* fh2_Mushit_zvstheta = nullptr; //!

  public:
    ClassDefOverride(R3BMusicOnlineSpectra, 2)
};
