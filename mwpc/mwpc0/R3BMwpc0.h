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
// -----                R3BMwpc0 header file                -----
// -----      Created 06/10/19 by J.L. Rodriguez-Sanchez    -----
// --------------------------------------------------------------

#pragma once

#include "R3BDetector.h"

#include <Rtypes.h>
#include <TClonesArray.h>
#include <TGeoMatrix.h>
#include <TLorentzVector.h>
#include <TVector3.h>

#include <memory>
#include <string>

class FairVolume;
class R3BMwpcPoint;

class R3BMwpc0 : public R3BDetector
{
  public:
    /** Default constructor **/
    R3BMwpc0();

    /** Standard constructor.
     *@param geoFile name of the ROOT geometry file
     *@param trans   position
     *@param rot     rotation
     */
    R3BMwpc0(const TString& geoFile, const TGeoTranslation& trans, const TGeoRotation& rot = TGeoRotation());

    /** Standard constructor.
     *@param geoFile name of the ROOT geometry file
     *@param combi   position + rotation
     */
    R3BMwpc0(const TString& geoFile, const TGeoCombiTrans& combi = TGeoCombiTrans());

    /** Destructor **/
    ~R3BMwpc0() override;

    /** Method ProcessHits
     **
     ** Defines the action to be taken when a step is inside the
     ** active volume. Creates a R3BMwpcPoint and adds it to the
     ** collection.
     *@param vol  Pointer to the active volume
     **/
    Bool_t ProcessHits(FairVolume* vol = nullptr) override;

    Bool_t CheckIfSensitive(std::string name) override;

    /** Method EndOfEvent
     **
     ** If verbosity level is set, print hit collection at the
     ** end of the event and resets it afterwards.
     **/
    void EndOfEvent() override;

    /** Registers the hit collection in the ROOT manager **/
    void Register() override;

    /** Accessor to the hit collection **/
    TClonesArray* GetCollection(Int_t iColl) const override;

    /** Screen output of hit collection **/
    void Print(Option_t* option = "") const override;

    /** Clears the hit collection **/
    void Reset() override;

    /** Copies the hit collection with a given track index offset
     *@param cl1     Origin
     *@param cl2     Target
     *@param offset  Index offset
     **/
    void CopyClones(TClonesArray* cl1, TClonesArray* cl2, Int_t offset) override;

    void Initialize() override;
    void SetSpecialPhysicsCuts() override;

  private:
    /** Adds a R3BMwpcPoint to the hit collection **/
    R3BMwpcPoint* AddPoint(Int_t trackID,
                           Int_t detID,
                           Int_t detCopyID,
                           const TVector3& posIn,
                           const TVector3& posOut,
                           const TVector3& momIn,
                           const TVector3& momOut,
                           Double_t time,
                           Double_t length,
                           Double_t eLoss);

    /** Resets the private members for the track parameters **/
    void ResetParameters();

    // Track information to be stored until the track leaves the active volume
    TLorentzVector fPosIn; //! position when entering active volume
    TLorentzVector fMomIn; //! momentum when entering active volume
    Double_t fTime = 0.;   //! time when entering active volume
    Double_t fLength = 0.; //! length when entering active volume
    Double_t fELoss = 0.;  //! energy loss
    Int_t fPosIndex = 0;   //!

    std::unique_ptr<TClonesArray> fMwpcPoints; //! The hit collection

  public:
    ClassDefOverride(R3BMwpc0, 1);
};
