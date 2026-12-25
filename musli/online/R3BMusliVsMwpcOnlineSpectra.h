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
#include <array>
#include <vector>

class TCanvas;
class TClonesArray;
class TH1;
class TH2D;
class R3BTGeoPar;

/**
 * This task reads MUSLI and MWPC data and plots online histograms with their correlations
 */
class R3BMusliVsMwpcOnlineSpectra : public FairTask
{
  public:
    /**
     * Default constructor.
     * Creates an instance of the task with default parameters.
     */
    R3BMusliVsMwpcOnlineSpectra();

    /**
     * Standard constructor.
     * Creates an instance of the task.
     * @param name a name of the task.
     * @param iVerbose a verbosity level.
     * @param namedet1 name of the first Mwpc.
     * @param namedet2 name of the second Mwpc.
     */
    R3BMusliVsMwpcOnlineSpectra(const TString& name,
                                Int_t iVerbose = 1,
                                const TString& namedet1 = "Mwpc1",
                                const TString& namedet2 = "Mwpc0");

    /**
     * Destructor.
     * Frees the memory used by the object.
     */
    ~R3BMusliVsMwpcOnlineSpectra() override = default;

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

    void SetParContainers() override;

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
    // Data, geometry and histograms of each Mwpc
    struct Mwpc
    {
        TString name;                 // name of the detector: Mwpc0, Mwpc1, ...
        TClonesArray* hits = nullptr; // Array with hit items of mwpc
        R3BTGeoPar* geo = nullptr;

        std::vector<TH2D*> fh2_mapDTvsX; // one per group of anodes
        std::vector<TH2D*> fh2_calDTvsX; // one per group of anodes
        std::vector<TH2D*> fh2_hitEvsX;  // one per type of anodes
        std::vector<TH2D*> fh2_hitZvsX;  // one per type of anodes
        std::vector<TH2D*> fh2_hitXvsX;  // one per type of anodes
        TH2D* fh2_hitTvsX = nullptr;
    };

    void CreateHistos();

    /** X position in the Mwpc for the events with one hit, -100 mm otherwise **/
    static Double_t GetPosX(const Mwpc& mwpc);

    /** Draws the histogram and adds it to the list of histograms to be reset **/
    void AddHist(TCanvas* canvas, Int_t pad, TH1* hist, const char* xTitle, const char* yTitle);

    TClonesArray* fMapMusli = nullptr; //! Array with mapped level items
    TClonesArray* fCalMusli = nullptr; //! Array with cal level items
    TClonesArray* fHitMusli = nullptr; //! Array with hit level items
    std::array<Mwpc, 2> fMwpcs;        //! First and second Mwpcs

    Int_t fNEvents = 0; // Event counter

    // Canvases and histograms are owned by ROOT
    std::vector<TCanvas*> fMapCanvas; //! Canvases - MapMusli and HitMwpc
    std::vector<TCanvas*> fCalCanvas; //! Canvases - CalMusli and HitMwpc
    std::vector<TCanvas*> fHitCanvas; //! Canvases - HitMusli and HitMwpc
    std::vector<TH1*> fHistos;        //! All the histograms

  public:
    ClassDefOverride(R3BMusliVsMwpcOnlineSpectra, 2)
};
