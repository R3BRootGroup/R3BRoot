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
class TH1D;
class TH1F;
class TH1I;
class TH2D;
class TH2F;
class TH2I;

/**
 * This task reads MUSLI data (MUSIC light ion) and plots online histograms
 */
class R3BMusliOnlineSpectra : public FairTask
{
  public:
    /**
     * Default constructor.
     * Creates an instance of the task with default parameters.
     */
    R3BMusliOnlineSpectra();

    /**
     * Standard constructor.
     * Creates an instance of the task.
     * @param name a name of the task.
     * @param iVerbose a verbosity level.
     */
    R3BMusliOnlineSpectra(const TString& name, Int_t iVerbose = 1);

    /**
     * Destructor.
     * Frees the memory used by the object.
     */
    ~R3BMusliOnlineSpectra() override = default;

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
    void CreateMappedHistos();
    void CreateCalHistos();
    void CreateHitHistos();

    void FillMappedHistos();
    void FillCalHistos();
    void FillHitHistos();

    /** Draws the histogram and adds it to the list of histograms to be reset **/
    void AddHist(TCanvas* canvas, Int_t pad, TH1* hist, const char* xTitle, const char* yTitle);

    TClonesArray* fMapItemsMusli = nullptr; //! Array with mapped items
    TClonesArray* fCalItemsMusli = nullptr; //! Array with cal items
    TClonesArray* fHitItemsMusli = nullptr; //! Array with hit items

    Int_t fNEvents = 0; // Event counter

    // Canvases and histograms are owned by ROOT
    std::vector<TCanvas*> fMapCanvas;   //! Canvases at MAPPED level
    std::vector<TCanvas*> fCalCanvas;   //! Canvases at CAL level
    std::vector<TCanvas*> fHitCanvas;   //! Canvases at HIT level
    std::vector<TCanvas*> fHitCanvas2D; //! Correlations at HIT level, not stored in the output file
    std::vector<TH1*> fHistos;          //! All the histograms

    // Histograms for Mapped data
    TH1I* fh1_Muslimap_mult = nullptr;            //!
    TH2I* fh2_Muslimap_mult = nullptr;            //!
    std::vector<TH1I*> fh1_Muslimap_E;            //! one per group of anodes
    std::vector<TH1I*> fh1_Muslimap_DT;           //! one per group of anodes
    std::vector<TH2I*> fh2_Muslimap_EvsDT;        //! one per group of anodes
    std::vector<TH2I*> fh2_Muslimap_EvsE;         //! one per pair of consecutive groups of the same type
    std::vector<TH2I*> fh2_Muslimap_DTvsDT;       //! one per pair of consecutive groups of the same type
    std::vector<TH1F*> fh1_Muslimap_Emean;        //! for the types with 2, 4 and 8 anodes
    std::vector<TH2F*> fh2_Muslimap_EmeanVsEmean; //! one per pair of types
    TH1I* fh1_Muslimap_DeltaDT = nullptr;         //!
    std::vector<TH1D*> fh1_Muslimap_TchTtrig;     //! one per group of anodes
    TH1D* fh1_Muslimap_TrefTtrig = nullptr;       //!

    // Histograms for Cal data
    TH1I* fh1_Muslical_mult = nullptr;  //!
    TH2I* fh2_Muslical_mult = nullptr;  //!
    std::vector<TH1D*> fh1_Muslical_E;  //! one per group of anodes
    std::vector<TH1D*> fh1_Muslical_DT; //! one per group of anodes

    // Histograms for Hit data
    std::vector<TH1D*> fh1_Muslihit_E;        //! one per type of anodes
    std::vector<TH1D*> fh1_Muslihit_Z;        //! one per type of anodes
    std::vector<TH2D*> fh2_Muslihit_EvsX;     //! one per type of anodes
    std::vector<TH2D*> fh2_Muslihit_ZvsX;     //! one per type of anodes
    std::vector<TH2D*> fh2_Muslihit_EvsTheta; //! one per type of anodes
    std::vector<TH2D*> fh2_Muslihit_ZvsTheta; //! one per type of anodes
    TH1D* fh1_Muslihit_Theta = nullptr;       //!

  public:
    ClassDefOverride(R3BMusliOnlineSpectra, 2)
};
