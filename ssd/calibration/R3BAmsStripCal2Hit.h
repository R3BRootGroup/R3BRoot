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

// ----------------------------------------------------------------------
// -----                                                            -----
// -----                     R3BAmsStripCal2Hit                     -----
// -----             Created 01/06/18 by J.L. Rodriguez-Sanchez     -----
// ----------------------------------------------------------------------

#pragma once

#include <FairTask.h>

#include <Rtypes.h>
#include <TClonesArray.h>
#include <TH1F.h>
#include <TString.h>

#include <memory>
#include <vector>

class R3BAmsHitData;
class R3BAmsMappingPar;
class TSpectrum;
class TVector3;

class R3BAmsStripCal2Hit : public FairTask
{
  public:
    /** Default constructor **/
    R3BAmsStripCal2Hit();

    /** Standard constructor **/
    R3BAmsStripCal2Hit(const TString& name, Int_t iVerbose = 1);

    /** Destructor **/
    ~R3BAmsStripCal2Hit() override;

    /** Virtual method Exec **/
    void Exec(Option_t* /*option*/) override;

    /** Virtual method Reset **/
    virtual void Reset();

    // Fair specific
    /** Virtual method Init **/
    InitStatus Init() override;

    /** Virtual method ReInit **/
    InitStatus ReInit() override;

    /** Virtual method Finish **/
    void Finish() override {}

    /** Virtual method SetParContainers **/
    void SetParContainers() override;

    /** Accessor for selecting online mode **/
    void SetOnline(Bool_t option) { fOnline = option; }

    /** Accessor for selecting max. number of clusters per ams detector **/
    void SetMaxNumClusters(Int_t max) { fMaxNumClusters = max; }

    /** Accessor to set up the threshold for the cluster energy sum **/
    void SetClusterEnergy(Float_t thsum) { fThSum = thsum; }

  private:
    // Group of consecutive strips with signal
    struct Cluster
    {
        Double_t energy;   // sum of the energies
        Double_t position; // center of gravity in mm
    };

    void SetParameter();

    /** Clusters above the threshold, sorted by the amplitude of their peaks. The strips used are set to zero **/
    std::vector<Cluster> FindClusters(TH1F& hist, Double_t pitch);

    /** Private method AddHitData **/
    //** Adds a AmsHitData to the HitCollection
    R3BAmsHitData* AddHitData(Int_t detid,
                              Int_t numhit,
                              const Cluster& clusterS,
                              const Cluster& clusterK,
                              const TVector3& master,
                              Int_t mulS,
                              Int_t mulK);

    Float_t fThSum = 50.;
    Int_t fMaxNumDet = 6;
    Int_t fMaxNumClusters = 3; // Max number of clusters per ams detector
    Bool_t fOnline = kFALSE;   // Don't store data for online

    R3BAmsMappingPar* fMap_Par = nullptr;        //! Parameter container with mapping
    TClonesArray* fAmsStripCalDataCA = nullptr;  //! Array with AMS Cal-input data
    std::unique_ptr<TClonesArray> fAmsHitDataCA; //! Array with AMS Hit-output data

    std::unique_ptr<TSpectrum> fSpectrum;     //! To look for the peaks
    std::vector<std::unique_ptr<TH1F>> fHams; //! Energy of the strips, two per detector: S-side and K-side

  public:
    // Class definition
    ClassDefOverride(R3BAmsStripCal2Hit, 2);
};
