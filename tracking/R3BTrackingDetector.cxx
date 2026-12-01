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

#include "R3BTrackingDetector.h"
#include "R3BHit.h"
#include "R3BTGeoPar.h"

#include "FairLogger.h"
#include "FairRootManager.h"
#include "FairRuntimeDb.h"

#include "TClonesArray.h"
#include "TLine.h"
#include "TMath.h"
#include "TRotation.h"
#include <iostream>
#include <cmath>

using namespace std;

R3BTrackingDetector::R3BTrackingDetector(const char* detectorName,
                                         EDetectorType type,
                                         const char* geoParName,
                                         const char* hitArray)
    : fDetectorName(detectorName)
    , fGeoParName(geoParName)
    , fDataName(hitArray)
    , section(type)
    , fArrayHits(NULL)
{
    // resolutions (for chi2)
    res_x = 1; // dummy values that allow calculating chi2
    res_y = 1;
    res_t = 1;
    thickness = 1.;
}

R3BTrackingDetector::~R3BTrackingDetector() {}

InitStatus R3BTrackingDetector::Init()
{
    Double_t offset_z = 0.;

    if (GetDetectorName().Contains("fi"))
    {
        offset_z = 0.;
    }

    if (GetDetectorName().EqualTo("tofd"))
    {
        offset_z = 0.; //-0.25;
    }

    fGeo->printParams();

    pos0 = TVector3(0., 0., offset_z);
    pos1 = TVector3(fGeo->GetDimX(), fGeo->GetDimY(), offset_z);
    pos2 = TVector3(-fGeo->GetDimX(), fGeo->GetDimY(), offset_z);

    pos0.RotateY(fGeo->GetRotY() * TMath::DegToRad());
    pos1.RotateY(fGeo->GetRotY() * TMath::DegToRad());
    pos2.RotateY(fGeo->GetRotY() * TMath::DegToRad());

    TVector3 trans(fGeo->GetPosX(), fGeo->GetPosY(), fGeo->GetPosZ());

    pos0 += trans;
    pos1 += trans;
    pos2 += trans;

    norm = ((pos1 - pos0).Cross(pos2 - pos0)).Unit();

   // cout << "In Tracking Detector: " << norm.X() << ", " << norm.Y() << ", " << norm.Z() << endl;
    pos0.Print();
    pos1.Print();
    pos2.Print();

    res_x = fGeo->GetSigmaX();
    res_y = fGeo->GetSigmaY();
    thickness = fGeo->GetDimZ();

    // get access to hit data
    if (!fDataName.EqualTo(""))
    {
        fArrayHits = (TClonesArray*)FairRootManager::Instance()->GetObject(fDataName);
        if (NULL == fArrayHits)
        {
            LOG(error) << "No " << fDataName << " array found in input file.";
            return kERROR;
        }
    }

    return kSUCCESS;
}

void R3BTrackingDetector::CopyHits()
{
    if (NULL == fArrayHits)
    {
        return;
    }
    hits.clear();
    free_hit.clear();
    for (Int_t i = 0; i < fArrayHits->GetEntriesFast(); i++)
    {
        R3BHit* hit = (R3BHit*)fArrayHits->At(i);
        hit->SetHitId(i);
        hits.push_back(hit);
        free_hit[i] = true;
    }
}

void R3BTrackingDetector::CopyToBuffer()
{
    if (NULL == fArrayHits)
    {
        return;
    }
    std::vector<R3BHit> l_hits;
    for (Int_t i = 0; i < fArrayHits->GetEntriesFast(); i++)
    {
        R3BHit* hit = (R3BHit*)fArrayHits->At(i);
        hit->SetHitId(i);
        l_hits.push_back(*hit);
    }
    // LOG(info) << "####### " << l_hits.size();
    events.push_back(l_hits);
    // LOG(info) << "------- " << events.size();
}

void R3BTrackingDetector::TakeHitsFromBuffer(Int_t iev)
{
    if (iev >= events.size())
    {
        return;
    }

    hits.clear();
    for (Int_t ihit = 0; ihit < events[iev].size(); ihit++)
    {
        hits.push_back(&events[iev].at(ihit));
    }

    // LOG(info) << "======= " << hits.size();
}

void R3BTrackingDetector::GlobalToLocalMomentum(const TVector3& p_global, TVector3& p_local)
{
    // Rotation matrix around the Y-axis
    TRotation rot;
    Double_t angle = fGeo->GetRotY();
    if(abs(angle) > 180.) angle += 180.;
    rot.RotateY(angle * TMath::DegToRad());
    
    // Invert the rotation to transform from Global -> Local
    rot.Invert(); 
    
    // Apply the inverted rotation to the vector
    p_local = rot * p_global;
    
}
void R3BTrackingDetector::LocalToGlobalMomentum(TVector3& p_global, TVector3 p_local)
{
    
    // Rotation matrix around the Y-axis (Positive rotation for Local -> Global)
    TRotation rot;
    Double_t angle = fGeo->GetRotY();
    if(abs(angle) > 180.) angle += 180.;
    rot.RotateY(angle * TMath::DegToRad());
    
    // Apply the rotation matrix to the vector
    p_global = rot * p_local;
    
}

void R3BTrackingDetector::GlobalToLocal(const TVector3& posGlobal, Double_t& x_local, Double_t& y_local)
{
    TVector3 local = posGlobal - pos0;
    local.RotateY(-fGeo->GetRotY() * TMath::DegToRad());
    x_local = local.X();
    y_local = local.Y();
    Double_t z_local = local.Z();
    //  cout<< "GlobalToLocal:"<<endl;
    //  cout << "pos0: " << pos0.X() << "  " << pos0.Y() << "  " << pos0.Z() << endl;
    //  cout << "GlobalToLocal Local x: " << x_local << " y: " << y_local <<  " z: " << z_local <<endl;
    //  cout << "global x: " << posGlobal.X() << " y: " << posGlobal.Y() << " z: " << posGlobal.Z() << endl;
}

void R3BTrackingDetector::LocalToGlobal(TVector3& posGlobal, Double_t x_local, Double_t y_local)
{
    posGlobal = TVector3(x_local, y_local, 0.);
    posGlobal.RotateY(fGeo->GetRotY() * TMath::DegToRad());
    posGlobal = posGlobal + pos0;
    //  cout << "LocalToGlobal: "<<endl;
    //  cout << "Local x: " << x_local << " y: " << y_local << endl;
    //  cout << "global x: " << posGlobal.X() << " y: " << posGlobal.Y() << " z: " << posGlobal.Z() << endl;
}

Double_t R3BTrackingDetector::GetEnergyLoss(const R3BTrackingParticle* particle)
{
    // Energy loss is in MeV
    
    TVector3 mom_track = particle->GetMomentum().Unit();

    Double_t Z2 = fGeo->GetZ();
    Double_t A2 = fGeo->GetA();
    Double_t density = fGeo->GetDensity();
    Double_t I = fGeo->GetI();
    Double_t dx = 2. * fGeo->GetDimZ() * density;
    // cout << "Ionization: " << I << endl;
    Double_t Z1 = abs(particle->GetCharge());
    const Double_t K = 0.307075;
    const Double_t me = 0.5109989461;
    Double_t beta = particle->GetBeta();
    Double_t gamma = particle->GetGamma();
    Double_t bg2 = (beta * gamma) * (beta * gamma);
    Double_t m = particle->GetMass() * 1000.;
    Double_t p_total = particle->GetMomentum().Mag() * 1.e3;
    Double_t E_total = std::sqrt(p_total * p_total + m * m);
    
    //    Double_t Tmax = 2. * me * TMath::Power(beta * gamma, 2);
    Double_t Tmax = 2. * me * TMath::Power(beta * gamma, 2) / (1. + (2. * gamma * me) / m + TMath::Power(me / m, 2));
    // cout << "Test: " << Tmax << endl;
    Double_t h_omega = 28.816 * 1e-6 * TMath::Sqrt(density * Z2 / A2);
    /*
        Double_t eloss = dx * K * TMath::Power(Z1, 2) * Z2 / A2 / TMath::Power(beta, 2) *
                         (0.5 * TMath::Log(2 * me * beta * beta * gamma * gamma * Tmax / (I * I)) - beta * beta -
                          (TMath::Log(h_omega / I) + TMath::Log(beta * gamma) - 0.5));
    */
    Double_t eloss = dx * K * TMath::Power(Z1, 2) * Z2 / A2 / TMath::Power(beta, 2) *
                     (0.5 * TMath::Log(2 * me * beta * beta * gamma * gamma * Tmax / (I * I)) - beta * beta);
    
    const double xi = (K / 2.0) * TMath::Power(Z1, 2) * Z2 / A2 / TMath::Power(beta, 2) * dx;

    // Compute Most Probable Value (Delta E_MPV)
    // Formula: xi * [ ln( (2 * m_e * c^2 * beta^2 * gamma^2 * xi) / I^2 ) + 0.200 - beta^2 ]
    const double log_term = std::log((2.0 * me * me * bg2 * xi) / (I * I));
    double deltaE_MPV = xi * (log_term + 0.200 - beta * beta);

    // Physical safeguard: energy loss cannot be negative or exceed total kinetic energy
    const double T_kin = E_total - m;
    if (deltaE_MPV < 0.0) deltaE_MPV = 0.0;
    if (deltaE_MPV > T_kin) deltaE_MPV = T_kin;
    
    //cout<<"ELOSS TEST: "<<eloss<<" "<<deltaE_MPV<<endl;
    //eloss = deltaE_MPV;
    //cout<<"dE = "<<eloss<<endl;
    return eloss;
}

Double_t R3BTrackingDetector::GetEnergyLossStraggling(const R3BTrackingParticle* particle)
{

    Double_t Z1 = abs(particle->GetCharge());
	// 1. Calculate Bohr Straggling Variance (dE^2) in GeV^2
	Double_t material_thickness_cm = 2. * fGeo->GetDimZ(); 
	Double_t target_Z = fGeo->GetZ();
	Double_t target_A = fGeo->GetA();
	Double_t density = fGeo->GetDensity();

	// Bohr constant factor ~ 0.1569 MeV²*cm^2/g -> converted to GeV^2
	Double_t bohr_constant = 0.1569 * 1.e-6; 
	Double_t charge = particle->GetCharge();

	Double_t sigma_E_squared = bohr_constant * (charge * charge) * (target_Z / target_A) * density * material_thickness_cm;
	
	return sigma_E_squared;
}


void R3BTrackingDetector::SetParContainers()
{
    // fetch geometry and position of detector
    fGeo = (R3BTGeoPar*)FairRuntimeDb::instance()->getContainer(fGeoParName);
}

void R3BTrackingDetector::Draw(Option_t*)
{
    TLine* l11 = new TLine(-pos1.X(), pos1.Z(), -pos2.X(), pos2.Z());
    l11->SetLineWidth(3.);
    l11->SetLineColor(3);
    l11->Draw();
}

ClassImp(R3BTrackingDetector)
