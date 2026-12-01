/******************************************************************************
 *   Copyright (C) 2019 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2019 Members of R3B Collaboration                          *
 *                                                                            *
 *             This software is distributed under the terms of the            *
 *                 GNU General Public Licence (GPL) version 3,                *
 *                    copied verbatim in the file "LICENSE".                  *
 *                                                                            *
 * In applying this license GSI does not waive the privileges and immunities  *
 * granted to it by virtue of its status as an Intergovernmental Organization *
 * or submit itself to any jurisdiction.                                      *
 ******************************************************************************/

#include "R3BFi32DigitizerHit.h"
#include "FairLogger.h"
#include "FairRootManager.h"
#include "FairRunAna.h"
#include "FairRuntimeDb.h"
#include "TClonesArray.h"

// includes for modeling
#include "TGeoBBox.h"
#include "TGeoCompositeShape.h"
#include "TGeoManager.h"
#include "TGeoMaterial.h"
#include "TGeoMatrix.h"
#include "TGeoMedium.h"
#include "TGeoShapeAssembly.h"
#include "TParticle.h"
#include "TVirtualMC.h"

#include "TH1F.h"
#include "TH2F.h"
#include "TMath.h"
#include "TRandom.h"
#include "TVector3.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "R3BFibPoint.h"
#include "R3BMCTrack.h"

using std::cout;
using std::endl;
using namespace std;

R3BFi32DigitizerHit::R3BFi32DigitizerHit()
    : FairTask("R3B Fi32 Digitization scheme ")
    , fFi32Points(NULL)
{

    esigma = 0.001;
    tsigma = 0.01;
    ysigma = 1;
    xsigma = 1;
}

R3BFi32DigitizerHit::R3BFi32DigitizerHit(Double_t e, Double_t t, Double_t x, Double_t y)
    : FairTask("R3B Fi32 Digitization scheme ")
    , fFi32Points(NULL)
{

    esigma = e;
    tsigma = t;
    ysigma = y;
    xsigma = x;
}

R3BFi32DigitizerHit::~R3BFi32DigitizerHit() {}

void R3BFi32DigitizerHit::SetEnergyResolution(Double_t e) { esigma = e; }
void R3BFi32DigitizerHit::SetTimeResolution(Double_t t) { tsigma = t; }
void R3BFi32DigitizerHit::SetXPositionResolution(Double_t x) { xsigma = x; }
void R3BFi32DigitizerHit::SetYPositionResolution(Double_t y) { ysigma = y; }

InitStatus R3BFi32DigitizerHit::Init()
{

    // Get input array
    FairRootManager* ioman = FairRootManager::Instance();
    if (!ioman)
        LOG(fatal) << "Init:No FairRootManager";
    fFi32Points = (TClonesArray*)ioman->GetObject("Fi32Point");

    fMCTrack = (TClonesArray*)ioman->GetObject("MCTrack");

    // Register output array DchDigi
    fFi32Hits = new TClonesArray("R3BFiberMAPMTHitData", 10000);
    ioman->Register("Fi32Hit", "Digital response in Fi32", fFi32Hits, kTRUE);

    // for sigmas
    prnd = new TRandom3();

    return kSUCCESS;
}

void R3BFi32DigitizerHit::Exec(Option_t* opt)
{
    Reset();

    auto Digitize = [this](TClonesArray* Points, TClonesArray* Hits, Int_t NumOfFibers) {
        Int_t entryNum = Points->GetEntries();

        if (!entryNum)
            return;

        // creating the storage for energy and time for each PMT
        std::vector<Double_t>* energy = new std::vector<Double_t>[NumOfFibers];
        std::vector<Double_t>* time = new std::vector<Double_t>[NumOfFibers];
        std::vector<Double_t>* x = new std::vector<Double_t>[NumOfFibers];
        std::vector<Double_t>* y = new std::vector<Double_t>[NumOfFibers];
        std::vector<Double_t>* z = new std::vector<Double_t>[NumOfFibers];

        for (Int_t i = 0; i < NumOfFibers; ++i)
        {
            time[i].push_back(99999);
            energy[i].push_back(0);
            x[i].push_back(0);
            y[i].push_back(0);
            z[i].push_back(0);
        }

        struct TempHit
        {
            Int_t fiberID;
            Double_t Energy;
            Double_t Time;
            Double_t X;
            Double_t Y;
            Double_t Z;

            TempHit(Int_t id, Double_t e, Double_t t, Double_t x, Double_t y, Double_t z)
                : fiberID(id)
                , Energy(e)
                , Time(t)
                , X(x)
                , Y(y)
                , Z(z)
            {
            }
        };

        // ordering the hits in time

        std::vector<TempHit> TempHits;

        for (Int_t i = 0; i < entryNum; ++i)
        {
            R3BFibPoint* data_element = (R3BFibPoint*)Points->At(i);

            TempHits.push_back(TempHit(data_element->GetDetectorID(),
                                       data_element->GetEnergyLoss(),
                                       data_element->GetTime(),
                                       (data_element->GetXIn() + data_element->GetXOut()) / 2.,
                                       (data_element->GetYIn() + data_element->GetYOut()) / 2.,
                                       (data_element->GetZIn() + data_element->GetZOut()) / 2.));
        }

        std::sort(TempHits.begin(), TempHits.end(), [](const TempHit& lhs, const TempHit& rhs) {
            return lhs.Time < rhs.Time;
        });

        // registering the hits in the PMTs

        for (TempHit& Hit : TempHits)
        {
            if (Hit.Energy < 0.0001)
            {
                continue;
            }

            Int_t fiberID = Hit.fiberID;

            LOG(debug) << "Hit Fi32 in: fiber: " << Hit.fiberID << " x: " << Hit.X << " y: " << Hit.Y
                       << " Eloss: " << Hit.Energy << " t: " << Hit.Time;

            if (Hit.Time - time[fiberID].back() < 30)
            {
                energy[fiberID].back() += Hit.Energy;
                x[fiberID].back() = (time[fiberID].back() > Hit.Time) ? Hit.X : x[fiberID].back();
                y[fiberID].back() = (time[fiberID].back() > Hit.Time) ? Hit.Y : y[fiberID].back();
                z[fiberID].back() = (time[fiberID].back() > Hit.Time) ? Hit.Z : z[fiberID].back();
                time[fiberID].back() = (time[fiberID].back() > Hit.Time) ? Hit.Time : time[fiberID].back();
            }
            else
            {
                energy[fiberID].push_back(Hit.Energy);
                time[fiberID].push_back(Hit.Time);
                x[fiberID].push_back(Hit.X);
                y[fiberID].push_back(Hit.Y);
                z[fiberID].push_back(Hit.Z);
            }
        }

        // creating the final hits

        for (Int_t i = 0; i < NumOfFibers; ++i)
        {
            for (Double_t& energyl : energy[i])
            {
                if (energyl > 0.0001)
                {
                    Double_t fiber_id = i;
                    LOG(debug) << "Hit Fi32 out: fiber: " << i << " x: " << (x[i].at(&energyl - energy[i].data()))
                               << " y: " << (y[i].at(&energyl - energy[i].data())) << " Eloss: " << energyl
                               << " t: " << time[i].at(&energyl - energy[i].data());
                    Double_t PositionX = -83.07132;
                    Double_t PositionY = 0.;
                    Double_t PositionZ = 634.4884;
                    Double_t RotationY = -13.99355;

                    TVector3 posGlobal;
                    posGlobal.SetX(x[i].at(&energyl - energy[i].data()));
                    posGlobal.SetY(y[i].at(&energyl - energy[i].data()));
                    posGlobal.SetZ(z[i].at(&energyl - energy[i].data()));

                    TVector3 pos0;
                    pos0.SetX(0);
                    pos0.SetY(0);
                    pos0.SetZ(0);
                    pos0.RotateY(RotationY * TMath::DegToRad());
                    TVector3 trans(PositionX, PositionY, PositionZ);
                    pos0 += trans;

                    TVector3 local = posGlobal - pos0;
                    local.RotateY(-RotationY * TMath::DegToRad());
                    Double_t x_local = local.X();
                    Double_t y_local = local.Y();

                    Bool_t granularity = true;
                    if (granularity)
                    {
                        LOG(debug) << "x before granularity: " << x_local;
                        x_local = -detector_width / 2. + fiber_thickness * (1 + air_layer) / 2. +
                                  double(fiber_id) * (1 + air_layer) * fiber_thickness;

                        // Double_t fiber_width = 0.1; // cm
                        // x_local = (int)((x_local + fiber_width / 2.) / fiber_width) * fiber_width;
                        LOG(debug) << "x after granularity: " << x_local;
                    }

                    Double_t qcharge0 = double((int)(470.61775 * energyl + 1.5642724 + 0.5));
                    Double_t qcharge = qcharge0;
                    Double_t func = 0.;
                    if (esigma < 1.)
                    {
                        qcharge = qcharge0;
					}
                    else{
                        if(qcharge0 == 2.){
							if(x_local < -25.) func = 5.7;
							else if(x_local >= -25 ){
								func =  7.1694 + 0.0383159 * x_local - 0.000241631 * TMath::Power(x_local,2) -
								        9.59372e-06 * TMath::Power(x_local,3) - 1.54396e-06 * TMath::Power(x_local,4);
							}
							else if(x_local >= 25.) func = 6.44;
                        
							qcharge = prnd->Gaus(func, 6.83814e-01);
						}
						if(qcharge0 == 6.){
							if(x_local < -22.) func = 8.5;
							else if(x_local >= -22 && x_local < 21) {
								func = 10.2786 + 0.028879 * x_local - 0.00472626 * TMath::Power(x_local,2) -
								       7.88017e-05 * TMath::Power(x_local,3) + 1.12128e-05 * TMath::Power(x_local,4) +
								       1.60239e-07 * TMath::Power(x_local,5) - 1.23231e-08 * TMath::Power(x_local,6);
							}
							else if(x_local >= 21) {
								func = 13.1702 - 0.148142 * x_local;
							}

							qcharge = prnd->Gaus(func,  6.43309e-01);

						}
					}

                    new ((*Hits)[Hits->GetEntries()])
                        R3BFiberMAPMTHitData(1,
                                             prnd->Gaus(x_local, xsigma),
                                             prnd->Gaus(y_local, ysigma),
                                             qcharge,
                                             prnd->Gaus(time[i].at(&energyl - energy[i].data()), tsigma),
                                             i + 1,
                                             0.,
                                             0.,
                                             0.,
                                             0.);
                }
            }
        }

        delete[] energy;
        delete[] time;
        delete[] x;
        delete[] y;
        delete[] z;
        TempHits.clear();
    };

    // running the digitizer for the Fi detectors

    if (fFi32Points)
    {
        Digitize(fFi32Points, fFi32Hits, fiber_nbr);
    }
}
// -------------------------------------------------------------------------

void R3BFi32DigitizerHit::Reset()
{
    if (fFi32Hits)
        fFi32Hits->Clear();
}

void R3BFi32DigitizerHit::Finish() {}

ClassImp(R3BFi32DigitizerHit)
