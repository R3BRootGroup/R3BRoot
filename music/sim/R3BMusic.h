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

// -------------------------------------------------------------------------
// -----                        R3BMusic header file                   -----
// -----                  Created 08/10/19 by JL Rodriguez             -----
// -------------------------------------------------------------------------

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
class R3BMusicPoint;

class R3BMusic : public R3BDetector
{
  public:
    /** Default constructor **/
    R3BMusic();

    /** Standard constructor.
     *@param geoFile name of the ROOT geometry file
     *@param trans   position
     *@param rot     rotation
     */
    R3BMusic(const TString& geoFile, const TGeoTranslation& trans, const TGeoRotation& rot = TGeoRotation());

    /** Standard constructor.
     *@param geoFile name of the ROOT geometry file
     *@param combi   position + rotation
     */
    R3BMusic(const TString& geoFile, const TGeoCombiTrans& combi = TGeoCombiTrans());

    /** Destructor **/
    ~R3BMusic() override;

    /** Method ProcessHits **/
    Bool_t ProcessHits(FairVolume* vol = nullptr) override;

    /** Virtual method EndOfEvent **/
    void EndOfEvent() override;

    /** Method Register **/
    void Register() override;

    /** Accessor to the hit collection **/
    TClonesArray* GetCollection(Int_t iColl) const override;

    /** Method Print **/
    void Print(Option_t* option = "") const override;

    /** Method Reset **/
    void Reset() override;

    Bool_t CheckIfSensitive(std::string name) override;

    void Initialize() override;

  private:
    /** Private method AddPoint  **/
    R3BMusicPoint* AddPoint(Int_t trackID,
                            Int_t detID,
                            Int_t detCopyID,
                            Double_t charge,
                            Double_t mass,
                            const TVector3& posIn,
                            const TVector3& posOut,
                            const TVector3& momIn,
                            const TVector3& momOut,
                            Double_t time,
                            Double_t length,
                            Double_t eLoss);

    /** Private method ResetParameters **/
    void ResetParameters();

    // Track information to be stored until the track leaves the active volume
    TLorentzVector fPosIn; //! position when entering active volume
    TLorentzVector fMomIn; //! momentum when entering active volume
    Double_t fTime = 0.;   //! time when entering active volume
    Double_t fLength = 0.; //! length when entering active volume
    Double_t fELoss = 0.;  //! energy loss
    Int_t fPosIndex = 0;   // not used, kept to read the old parameter files

    std::unique_ptr<TClonesArray> fMusicPoints; //! The point collection

  public:
    ClassDefOverride(R3BMusic, 1);
};
