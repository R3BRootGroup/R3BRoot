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

#include "R3BTPropagator.h"
#include "FairLogger.h"
#include "FairRKPropagator.h"
#include "FairRunAna.h"
#include "R3BGladFieldMap.h"
#include "R3BTGeoPar.h"
#include "R3BTrackingDetector.h"
#include "R3BTrackingParticle.h"
#include "TH2F.h"
#include "TLine.h"
#include "TMath.h"
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace std;

R3BTPropagator::R3BTPropagator(R3BGladFieldMap* field, Bool_t vis)
    : fFairProp(new FairRKPropagator(field))
    , fField(field)
    , fmTofGeo(NULL)
    , fVis(vis)
{
    // Define magnetic field boundaries ------------------------------------
    TVector3 pos(field->GetPositionX(), field->GetPositionY(), field->GetPositionZ());
    Double_t angle = field->GetYAngle() * TMath::DegToRad();
    fPlane1[0] = TVector3(0., 0., field->GetZmin());
    fPlane1[1] = TVector3(field->GetXmax(), field->GetYmax(), field->GetZmin());
    fPlane1[2] = TVector3(-field->GetXmax(), field->GetYmax(), field->GetZmin());
    fPlane2[0] = TVector3(0., 0., field->GetZmax());
    fPlane2[1] = TVector3(field->GetXmax(), field->GetYmax(), field->GetZmax());
    fPlane2[2] = TVector3(-field->GetXmax(), field->GetYmax(), field->GetZmax());
    for (Int_t i = 0; i < 3; i++)
    {
        fPlane1[i].RotateY(angle);
        fPlane1[i] += pos;
        fPlane2[i].RotateY(angle);
        fPlane2[i] += pos;
    }
    fNorm1 = ((fPlane1[1] - fPlane1[0]).Cross(fPlane1[2] - fPlane1[0])).Unit();
    fNorm2 = ((fPlane2[1] - fPlane2[0]).Cross(fPlane2[2] - fPlane2[0])).Unit();
    //----------------------------------------------------------------------

    // fVis = kTRUE;
    if (fVis)
    {
        fc4 = new TCanvas("c4", "", 50, 50, 800, 800);
        TH2F* h3 = new TH2F("h3", "", 180, -450., 450., 180, -100., 800.);
        h3->SetStats(kFALSE);
        h3->Draw();

        TLine* l1 = new TLine(-fPlane1[1].X(), fPlane1[1].Z(), -fPlane1[2].X(), fPlane1[2].Z());
        l1->SetLineColor(2);
        l1->Draw();
        TLine* l2 = new TLine(-fPlane2[1].X(), fPlane2[1].Z(), -fPlane2[2].X(), fPlane2[2].Z());
        l2->SetLineColor(2);
        l2->Draw();
        TLine* l3 = new TLine(-fPlane1[1].X(), fPlane1[1].Z(), -fPlane2[1].X(), fPlane2[1].Z());
        l3->SetLineColor(2);
        l3->Draw();
        TLine* l4 = new TLine(-fPlane1[2].X(), fPlane1[2].Z(), -fPlane2[2].X(), fPlane2[2].Z());
        l4->SetLineColor(2);
        l4->Draw();
    }
}

R3BTPropagator::~R3BTPropagator() {}

Bool_t R3BTPropagator::PropagateToDetector(R3BTrackingParticle* particle, R3BTrackingDetector* detector)
{
    // std::cout<<"In PropagateToDetector: "<<detector->GetDetectorName()<<std::endl;
    // detector->pos0.Print();
    // detector->pos1.Print();
    // detector->pos2.Print();

    if (fVis)
    {
        detector->Draw();
    }

    return PropagateToPlane(particle, detector->pos0, detector->pos1, detector->pos2);
}

Bool_t R3BTPropagator::PropagateToDetectorBackward(R3BTrackingParticle* particle, R3BTrackingDetector* detector, 
                                                TMatrixD& P_cov)
{
    if (fVis)
        detector->Draw();
    return PropagateToPlaneBackward(particle, detector->pos0, detector->pos1, detector->pos2, P_cov);
}
Bool_t R3BTPropagator::PropagateToDetectorForward(R3BTrackingParticle* particle, R3BTrackingDetector* detector, 
                                                TMatrixD& P_cov)
{
    if (fVis)
        detector->Draw();
    return PropagateToPlaneForward(particle, detector->pos0, detector->pos1, detector->pos2, P_cov);
}

Bool_t R3BTPropagator::PropagateToDetectorForwardRTS(R3BTrackingParticle* particle, R3BTrackingDetector* detector, 
                                                TMatrixD& P_cov, 
                                                TMatrixD& F_net)
{
    if (fVis)
        detector->Draw();
    return PropagateToPlaneForwardRTS(particle, detector->pos0, detector->pos1, detector->pos2, P_cov, F_net);
}
Bool_t R3BTPropagator::PropagateToPlane(R3BTrackingParticle* particle,
                                        const TVector3& v1,
                                        const TVector3& v2,
                                        const TVector3& v3)
{
    TVector3 intersect;
    Bool_t crossed;
    Double_t step = 0.;
    Bool_t result = false;

    LOG(debug2) << "Entered PropagateToPlane!" << endl;
    LOG(debug2) << "Magnetic field: " << endl;
    //  fPlane1[0].Print();
    //  fPlane2[1].Print();
    //  fPlane2[0].Print();

    TVector3 norm = ((v2 - v1).Cross(v3 - v1)).Unit(); // normalized vector of vector product of (v2-1) and (v3-v1)
    // Check if particle is already on plane
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
    TVector3 dist = (particle->GetPosition() - intersect);
    Double_t diff = dist.Mag();

    // if (TMath::Abs((particle->GetPosition() - v1).Dot(norm)) < 1e-6)
    if (TMath::Abs(diff) < 1.e-6)
    {
        LOG(debug2) << "Already at plane!" << endl;
        return kTRUE;
    }

    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane1[0], fNorm1, intersect);

    if (crossed)
    {
        LOG(debug2) << "crossed at glad entrance: " << crossed << " at:" << endl;
        //  intersect.Print();
        //   particle->GetPosition().Print();
        //   particle->GetMomentum().Print();

        LOG(debug2) << "Starting upstream of magnetic field boundaries...";
        if ((v1 - particle->GetPosition()).Mag() < (fPlane1[0] - particle->GetPosition()).Mag())
        {
            LOG(debug2) << "Propagating to end-plane and stop.";
            crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
            step = (intersect - particle->GetPosition()).Mag();
            //   cout<<"Step 1: "<<step<<", intersect & particle: "<<endl;
            // intersect.Print();
            // particle->GetPosition().Print();
            // particle->GetMomentum().Print();

            particle->SetPosition(intersect);
            particle->AddStep(step);
            return kTRUE;
        }

        LOG(debug2) << "Propagating to entrance of magnetic field.";

        // fVis = kTRUE;
        if (fVis)
        {
            //	cout<<"Line 1 to be plotted: xpart= "<<-particle->GetX()<<"; zpart= "<<particle->GetZ()<<", xinter=
            //"<<-intersect.X()<<
            //	", zinter= "<<intersect.Z()<<endl;
            TLine* l1 = new TLine(-particle->GetX(), particle->GetZ(), -intersect.X(), intersect.Z());
            l1->SetLineColor(1);
            l1->Draw();
        }

        step = (intersect - particle->GetPosition()).Mag();
        // cout<<"Step 2: "<<step<<", intersect: "<<endl;
        // intersect.Print();
        // particle->GetPosition().Print();
        // particle->GetMomentum().Print();

        particle->SetPosition(intersect);
        particle->AddStep(step);
        LOG(debug2) << intersect.X() << " " << intersect.Y() << " " << intersect.Z();
        // particle->GetPosition().Print();
        // particle->GetMomentum().Print();
    }
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane2[0], fNorm2, intersect);

    if (crossed)
    {
        LOG(debug2) << "will cross at the end of Bfeld: " << crossed << " at:";
        //	intersect.Print();
        //	particle->GetPosition().Print();
        //    particle->GetMomentum().Print();

        LOG(debug2) << "####### Propagating inside of field using RK4..." << endl;
        TVector3 tpos;
        // cout << "Test1: dist to det: " << (v1 - particle->GetPosition()).Mag() << ", dist to exit: " << (fPlane2[0] -
        // particle->GetPosition()).Mag() << ", xpart: "<<particle->GetX()<<", ypart: "<<particle->GetY()<<", zpart: "<<
        // particle->GetZ()<<endl;
        //  v1.Print();
        //  v2.Print();
        //   v3.Print();
        if ((v1 - particle->GetPosition()).Mag() < (fPlane2[0] - particle->GetPosition()).Mag())
        {
            LOG(debug2) << "Propagating to end-plane using RK4 and stop. Particle before: " << endl;
            tpos = particle->GetPosition();
            // particle->GetPosition().Print();
            // particle->GetMomentum().Print();
            // LOG(info) << particle->GetCharge();
            result = PropagateToPlaneRK(particle, v1, v2, v3);
            //  cout<<"particle after propagaging: "<<endl;
            // particle->GetPosition().Print();
            // particle->GetMomentum().Print();

            //  fVis = kTRUE;

            if (fVis)
            {
                TLine* l1 = new TLine(-tpos.X(), tpos.Z(), -particle->GetX(), particle->GetZ());
                l1->SetLineColor(1);
                l1->Draw();
            }
            // cout<<"Result: "<<result<<endl;
            return result;
        }

        LOG(debug2) << "Propagating to exit from magnetic field.";
        tpos = particle->GetPosition();
        result = PropagateToPlaneRK(particle, fPlane2[0], fPlane2[1], fPlane2[2]);

        //  fVis = true; // kTRUE;
        if (fVis)
        {
            TLine* l1 = new TLine(-tpos.X(), tpos.Z(), -particle->GetX(), particle->GetZ());
            l1->Draw();
        }
        if (!result)
        {
            return result;
        }
    }
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
    // cout << "crossed 3rd: " << crossed << " at:";
    // intersect.Print();
    if (crossed)
    {

        LOG(debug2) << "Propagating to end plane. Finish." << endl;

        //  fVis = kTRUE;
        if (fVis)
        {
            TLine* l1 = new TLine(-particle->GetX(), particle->GetZ(), -intersect.X(), intersect.Z());
            l1->Draw();
        }

        step = (intersect - particle->GetPosition()).Mag(); // * 0.1;

        // cout<<"Step 3: "<<step<<", interesct: "<<endl;
        // intersect.Print();
        particle->SetPosition(intersect);
        particle->AddStep(step);
        LOG(debug2);
        return kTRUE;
    }
    // LOG(error) << "!!! Failed !!!";
    return kFALSE;
}

Bool_t R3BTPropagator::PropagateToPlaneForwardRTS(R3BTrackingParticle* particle,
                                        const TVector3& v1,
                                        const TVector3& v2,
                                        const TVector3& v3, 
                                        TMatrixD& P_cov, 
                                        TMatrixD& F_net)
{
// Propagation forward in a setup: field start -> target -> fibers -> field end -> tofd
    TVector3 pos_start = particle->GetPosition();
    TVector3 intersect;
    TVector3 pos_end;
    Double_t step = 0.;
    Double_t delta_z = 0.;
    Bool_t crossed;
    Bool_t result = false;
    Bool_t writeout = false;
    //if(particle->GetCharge() == 2.) writeout = true;
    TMatrixD F_linear(5, 5);
    TMatrixD F_accumulator(5, 5);
	F_accumulator.UnitMatrix();
    
    
    if(writeout) cout << "**** Entered PropagateToPlaneForward ******" << endl;
    
    TVector3 norm = ((v2 - v1).Cross(v3 - v1)).Unit(); // normalized vector of vector product of (v2-1) and (v3-v1)
    if(writeout) cout<<"norm vector: "<<norm.X()<<" "<<norm.Y()<<" "<<norm.Z()<<endl;
    if(writeout) cout<<"v1 vector: "<<v1.X()<<" "<<v1.Y()<<" "<<v1.Z()<<endl;
    
    // Check if particle is already on plane
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
    TVector3 dist = (particle->GetPosition() - intersect);
    Double_t diff = dist.Mag();
    if(writeout) cout<<"Distance to plane: "<<diff<<endl;
    
    // if (TMath::Abs((particle->GetPosition() - v1).Dot(norm)) < 1e-6)
    if (TMath::Abs(diff) < 1.e-6)
    {
        if(writeout) cout << "Already at plane!" << endl;
        TMatrixD F_unit(5, 5);
        F_unit.UnitMatrix();
        F_net = F_unit * F_net;
        P_cov = F_unit * P_cov;
        if(writeout) cout<<"F_net: "<<F_net.Determinant()<<" "<<F_net(0,2)<<" "<<F_net(1,3)<<endl;

        return kTRUE;
    }
		
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane1[0], fNorm1, intersect);
    if(writeout) cout<<"Will field entrance be crossed? (this should not happen!)"<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<fPlane1[0].X()<<" "<<fPlane1[0].Y()<<" "<<fPlane1[0].Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<fNorm1.X()<<" "<<fNorm1.Y()<<" "<<fNorm1.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
    
    // Here crossed == 0, as field map starts before the target, fPlane1[0].Z()~ -116cm; if crossed == 1, something is wrong.
    if (crossed)
    {
        if(writeout) cout<<"In front of magnetic field - should not happen!: "<<particle->GetPosition().Z()<<", "<<particle->GetMomentum().Z()<<endl;
          
        if ((v1 - particle->GetPosition()).Mag() < (fPlane1[0] - particle->GetPosition()).Mag())
        {
            if(writeout) cout << "Propagating to detector plane in front of field - should not happen!! ";
            crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
            step = (intersect - particle->GetPosition()).Mag();
            particle->SetPosition(intersect);
            particle->AddStep(step);
            if(writeout) cout<<"After step= "<<step<<endl;
			if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
			if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    
            
            // Linear Covariance Update for the step to detector in front of the magnet
            pos_end = particle->GetPosition();
			TVector3 pos_diff = pos_end - pos_start;
			TVector3 pos_def_local = TransformGlobalToLocalPlane(pos_diff, v1, v2, v3); 
			F_linear.UnitMatrix();
			F_linear(0, 2) = pos_def_local.Z();
			F_linear(1, 3) = pos_def_local.Z();
        
			F_net = F_linear * F_net;
			if(writeout) cout<<"F_net: "<<F_net.Determinant()<<" "<<F_net(0,2)<<" "<<F_net(1,3)<<endl;		           
			P_cov = F_linear * P_cov * TMatrixD(TMatrixD::kTransposed, F_linear);
            return kTRUE;
        }

        if(writeout)  cout << "Propagating from detector to entrance of magnetic field. Should not happen!" <<endl;

        // fVis = kTRUE;
        if (fVis)
        {
            TLine* l1 = new TLine(-particle->GetX(), particle->GetZ(), -intersect.X(), intersect.Z());
            l1->SetLineColor(1);
            l1->Draw();
        }

        step = (intersect - particle->GetPosition()).Mag();
        particle->SetPosition(intersect);
        particle->AddStep(step);
		if(writeout) cout<<"After step= "<<step<<endl;
		if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
		if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
		if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    
        // Linear Covariance Update for the step from detector to entrance
        pos_end = particle->GetPosition();
		TVector3 pos_diff = pos_end - pos_start;
		TVector3 pos_def_local = TransformGlobalToLocalPlane(pos_diff, v1, v2, v3);
        F_linear.UnitMatrix();
        F_linear(0, 2) = pos_def_local.Z();
        F_linear(1, 3) = pos_def_local.Z(); 
        F_net = F_linear * F_net;   
        if(writeout) cout<<"F_net: "<<F_net.Determinant()<<" "<<F_net(0,2)<<" "<<F_net(1,3)<<endl;
        P_cov = F_linear * P_cov * TMatrixD(TMatrixD::kTransposed, F_linear);           
    }
    
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane2[0], fNorm2, intersect);
	if(writeout) cout<<"Check the field exit plane"<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<fPlane2[0].X()<<" "<<fPlane2[0].Y()<<" "<<fPlane2[0].Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<fNorm2.X()<<" "<<fNorm2.Y()<<" "<<fNorm2.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
  
    if (crossed)
    {
        if(writeout) cout<<"Particle going toward the exit plane of field: " << endl;
		
        TVector3 tpos;

        if ((v1 - particle->GetPosition()).Mag() < (fPlane2[0] - particle->GetPosition()).Mag())
        {
            if(writeout) cout<< "Propagating to detector-plane using RK4. " << endl;
            tpos = particle->GetPosition();
        
            //result = PropagateToPlaneRKKF5Part(particle, v1, v2, v3, F_accumulator);
            result = PropagateToPlaneRKKFAnalytical(particle, v1, v2, v3, F_accumulator);
            
        
    	    F_net = F_accumulator * F_net;
			if(writeout) cout<<"F_accumulator: "<<F_accumulator.Determinant()<<" "<<F_accumulator(0,2)<<" "<<F_accumulator(1,3)<<endl;
			if(writeout) cout<<"F_net: "<<F_net.Determinant()<<" "<<F_net(0,2)<<" "<<F_net(1,3)<<endl;
			P_cov = F_accumulator * P_cov * TMatrixD(TMatrixD::kTransposed, F_accumulator);
            
            if(writeout) cout<<"Particle momentum after RK: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle momentum after RK: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle charge after Rk: "<<particle->GetCharge()<<endl;
			
            //  fVis = kTRUE;

            if (fVis)
            {
                TLine* l1 = new TLine(-tpos.X(), tpos.Z(), -particle->GetX(), particle->GetZ());
                l1->SetLineColor(1);
                l1->Draw();
            }
           
            return result;
        }

        if(writeout) cout<<"Propagating to the exit of magnetic field."<<endl;
        tpos = particle->GetPosition();
        
        //result = PropagateToPlaneRKKF5Part(particle, fPlane2[0], fPlane2[1], fPlane2[2], F_accumulator);
        result = PropagateToPlaneRKKFAnalytical(particle, fPlane2[0], fPlane2[1], fPlane2[2], F_accumulator);
        
	    F_net = F_accumulator * F_net;
        if(writeout) cout<<"F_accumulator: "<<F_accumulator.Determinant()<<" "<<F_accumulator(0,2)<<" "<<F_accumulator(1,3)<<endl;
        if(writeout) cout<<"F_net: "<<F_net.Determinant()<<" "<<F_net(0,2)<<" "<<F_net(1,3)<<endl;
		P_cov = F_accumulator * P_cov * TMatrixD(TMatrixD::kTransposed, F_accumulator);
	    
		if(writeout) cout<<"Particle position after RK: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
		if(writeout) cout<<"Particle momentum after RK: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
		if(writeout) cout<<"Particle charge after RK: "<<particle->GetCharge()<<endl;

        //  fVis = true; // kTRUE;
        if (fVis)
        {
            TLine* l1 = new TLine(-tpos.X(), tpos.Z(), -particle->GetX(), particle->GetZ());
            l1->Draw();
        }
        if (!result)
        {
            return result;
        }
    }
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
	if(writeout) cout<<"Check behind the field"<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<v1.X()<<" "<<v1.Y()<<" "<<v1.Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<norm.X()<<" "<<norm.Y()<<" "<<norm.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
   
   
    if (crossed)
    {

        if(writeout) cout<< "Propagating from magnet exit to the last detector" << endl;

        //  fVis = kTRUE;
        if (fVis)
        {
            TLine* l1 = new TLine(-particle->GetX(), particle->GetZ(), -intersect.X(), intersect.Z());
            l1->Draw();
        }

        step = (intersect - particle->GetPosition()).Mag();

        particle->SetPosition(intersect);
        particle->AddStep(step);
		if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
		if(writeout) cout<<"Particle momentum at the end: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
		if(writeout) cout<<"Particle charge at the end: "<<particle->GetCharge()<<endl;
        
    
        pos_end = particle->GetPosition();
		TVector3 pos_diff = pos_end - pos_start;
		TVector3 pos_def_local = TransformGlobalToLocalPlane(pos_diff, v1, v2, v3);
        F_linear.UnitMatrix();
        F_linear(0, 2) = pos_def_local.Z();
        F_linear(1, 3) = pos_def_local.Z();
        
	    F_net = F_linear * F_net;
        if(writeout) cout<<"F_net: "<<F_net.Determinant()<<" "<<F_net(0,2)<<" "<<F_net(1,3)<<endl;
		P_cov = F_linear * P_cov * TMatrixD(TMatrixD::kTransposed, F_linear);
	    
        return kTRUE;
    }
    // LOG(error) << "!!! Failed !!!";
    
    return kFALSE;
}


Bool_t R3BTPropagator::PropagateToPlaneForward(R3BTrackingParticle* particle,
                                        const TVector3& v1,
                                        const TVector3& v2,
                                        const TVector3& v3, 
                                        TMatrixD& P_cov)
{
// Propagation forward in a setup: field start -> target -> fibers -> field end -> tofd
    TVector3 pos_start = particle->GetPosition();
    TVector3 intersect;
    TVector3 pos_end;
    Double_t step = 0.;
    Double_t delta_z = 0.;
    Bool_t crossed;
    Bool_t result = false;
    Bool_t writeout = false;
    //if(particle->GetCharge() == 2.) writeout = true;
    
    TMatrixD F_linear(5, 5);
    TMatrixD F_accumulator(5, 5);
	F_accumulator.UnitMatrix();
    
    
    if(writeout) cout << "**** Entered PropagateToPlaneForward ******" << endl;
    
    TVector3 norm = ((v2 - v1).Cross(v3 - v1)).Unit(); // normalized vector of vector product of (v2-1) and (v3-v1)
    if(writeout) cout<<"norm vector: "<<norm.X()<<" "<<norm.Y()<<" "<<norm.Z()<<endl;
    if(writeout) cout<<"v1 vector: "<<v1.X()<<" "<<v1.Y()<<" "<<v1.Z()<<endl;
    
    // Check if particle is already on plane
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
    TVector3 dist = (particle->GetPosition() - intersect);
    Double_t diff = dist.Mag();
    if(writeout) cout<<"Distance to plane: "<<diff<<endl;
    
    // if (TMath::Abs((particle->GetPosition() - v1).Dot(norm)) < 1e-6)
    if (TMath::Abs(diff) < 1.e-6)
    {
        if(writeout) cout << "Already at plane!" << endl;
        TMatrixD F_unit(5, 5);
        F_unit.UnitMatrix();
        P_cov = F_unit * P_cov;
        return kTRUE;
    }
		
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane1[0], fNorm1, intersect);
    if(writeout) cout<<"Will field entrance be crossed? (this should not happen!)"<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<fPlane1[0].X()<<" "<<fPlane1[0].Y()<<" "<<fPlane1[0].Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<fNorm1.X()<<" "<<fNorm1.Y()<<" "<<fNorm1.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
    
    // Here crossed == 0, as field map starts before the target, fPlane1[0].Z()~ -116cm; if crossed == 1, something is wrong.
    if (crossed)
    {
        if(writeout) cout<<"In front of magnetic field - should not happen!: "<<particle->GetPosition().Z()<<", "<<particle->GetMomentum().Z()<<endl;
          
        if ((v1 - particle->GetPosition()).Mag() < (fPlane1[0] - particle->GetPosition()).Mag())
        {
            if(writeout) cout << "Propagating to detector plane in front of field - should not happen!! ";
            crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
            step = (intersect - particle->GetPosition()).Mag();
            particle->SetPosition(intersect);
            particle->AddStep(step);
            if(writeout) cout<<"After step= "<<step<<endl;
			if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
			if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    
            
            // Linear Covariance Update for the step to detector in front of the magnet
            pos_end = particle->GetPosition();
			TVector3 pos_diff = pos_end - pos_start;
			TVector3 pos_def_local = TransformGlobalToLocalPlane(pos_diff, v1, v2, v3); 
			F_linear.UnitMatrix();
			F_linear(0, 2) = pos_def_local.Z();
			F_linear(1, 3) = pos_def_local.Z();
        
			P_cov = F_linear * P_cov * TMatrixD(TMatrixD::kTransposed, F_linear);
           
            return kTRUE;
        }

        if(writeout)  cout << "Propagating from detector to entrance of magnetic field. Should not happen!" <<endl;

        // fVis = kTRUE;
        if (fVis)
        {
            TLine* l1 = new TLine(-particle->GetX(), particle->GetZ(), -intersect.X(), intersect.Z());
            l1->SetLineColor(1);
            l1->Draw();
        }

        step = (intersect - particle->GetPosition()).Mag();
        particle->SetPosition(intersect);
        particle->AddStep(step);
		if(writeout) cout<<"After step= "<<step<<endl;
		if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
		if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
		if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    
        // Linear Covariance Update for the step from detector to entrance
        pos_end = particle->GetPosition();
		TVector3 pos_diff = pos_end - pos_start;
		TVector3 pos_def_local = TransformGlobalToLocalPlane(pos_diff, v1, v2, v3);
        F_linear.UnitMatrix();
        F_linear(0, 2) = pos_def_local.Z();
        F_linear(1, 3) = pos_def_local.Z(); 
               
	    P_cov = F_linear * P_cov * TMatrixD(TMatrixD::kTransposed, F_linear); 
            
    }
    
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane2[0], fNorm2, intersect);
	if(writeout) cout<<"Check the field exit plane"<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<fPlane2[0].X()<<" "<<fPlane2[0].Y()<<" "<<fPlane2[0].Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<fNorm2.X()<<" "<<fNorm2.Y()<<" "<<fNorm2.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
  
    if (crossed)
    {
        if(writeout) cout<<"Particle going toward the exit plane of field: " << endl;
		
        TVector3 tpos;

        if ((v1 - particle->GetPosition()).Mag() < (fPlane2[0] - particle->GetPosition()).Mag())
        {
            if(writeout) cout<< "Propagating to detector-plane using RK4. " << endl;
            tpos = particle->GetPosition();
        
            //result = PropagateToPlaneRKKF5Part(particle, v1, v2, v3, F_accumulator);
			result = PropagateToPlaneRKKFAnalytical(particle, v1, v2, v3, F_accumulator);
        
    	    P_cov = F_accumulator * P_cov * TMatrixD(TMatrixD::kTransposed, F_accumulator);
	    
            if(writeout) cout<<"Particle momentum after RK: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle momentum after RK: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle charge after Rk: "<<particle->GetCharge()<<endl;
			
            //  fVis = kTRUE;

            if (fVis)
            {
                TLine* l1 = new TLine(-tpos.X(), tpos.Z(), -particle->GetX(), particle->GetZ());
                l1->SetLineColor(1);
                l1->Draw();
            }
           
            return result;
        }

        if(writeout) cout<<"Propagating to the exit of magnetic field."<<endl;
        tpos = particle->GetPosition();
        
        //result = PropagateToPlaneRKKF5Part(particle, fPlane2[0], fPlane2[1], fPlane2[2], F_accumulator);
        result = PropagateToPlaneRKKFAnalytical(particle, fPlane2[0], fPlane2[1], fPlane2[2], F_accumulator);
        
	    P_cov = F_accumulator * P_cov * TMatrixD(TMatrixD::kTransposed, F_accumulator);
	    
		if(writeout) cout<<"Particle position after RK: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
		if(writeout) cout<<"Particle momentum after RK: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
		if(writeout) cout<<"Particle charge after RK: "<<particle->GetCharge()<<endl;

        //  fVis = true; // kTRUE;
        if (fVis)
        {
            TLine* l1 = new TLine(-tpos.X(), tpos.Z(), -particle->GetX(), particle->GetZ());
            l1->Draw();
        }
        if (!result)
        {
            return result;
        }
    }
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
	if(writeout) cout<<"Check behind the field"<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<v1.X()<<" "<<v1.Y()<<" "<<v1.Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<norm.X()<<" "<<norm.Y()<<" "<<norm.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
   
   
    if (crossed)
    {

        if(writeout) cout<< "Propagating from magnet exit to the last detector" << endl;

        //  fVis = kTRUE;
        if (fVis)
        {
            TLine* l1 = new TLine(-particle->GetX(), particle->GetZ(), -intersect.X(), intersect.Z());
            l1->Draw();
        }

        step = (intersect - particle->GetPosition()).Mag(); 

        particle->SetPosition(intersect);
        particle->AddStep(step);
		if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
		if(writeout) cout<<"Particle momentum at the end: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
		if(writeout) cout<<"Particle charge at the end: "<<particle->GetCharge()<<endl;
        
    
        pos_end = particle->GetPosition();
		TVector3 pos_diff = pos_end - pos_start;
		TVector3 pos_def_local = TransformGlobalToLocalPlane(pos_diff, v1, v2, v3);
        F_linear.UnitMatrix();
        F_linear(0, 2) = pos_def_local.Z();
        F_linear(1, 3) = pos_def_local.Z();
        
	    P_cov = F_linear * P_cov * TMatrixD(TMatrixD::kTransposed, F_linear);
        
        return kTRUE;
    }
    // LOG(error) << "!!! Failed !!!";
    return kFALSE;
}

Bool_t R3BTPropagator::PropagateToPlaneBackward(R3BTrackingParticle* particle,
                                                const TVector3& v1,
                                                const TVector3& v2,
                                                const TVector3& v3,
                                                TMatrixD& P_cov)
{
// Backward propagation for setup: tofd -> exit glad -> fi32/33 -> fi30/31 -> fi23b -> fi23a -> target 
	
    // Define the normal to the detector plane (oriented backward toward the target)
    TVector3 norm = ((v2 - v1).Cross(v3 - v1)).Unit(); 
    
    TVector3 pos_start = particle->GetPosition();
    TVector3 intersect;
    TVector3 pos_end;
    Double_t step = 0.;
    Double_t delta_z = 0.;
    Bool_t crossed = kFALSE;
    Bool_t result = kFALSE;
    
    TMatrixD F_linear(5, 5);
    TMatrixD F_accumulator(5, 5);
	F_accumulator.UnitMatrix();
    
    Bool_t writeout = false;
   // if(abs(particle->GetCharge()) == 2) writeout = true;

    // Check if the particle is already on the target plane to avoid division by zero
    if (TMath::Abs((particle->GetPosition() - v1).Dot(norm)) < 1e-6)
    {
        if(writeout) cout << "Already at plane!" << endl;
        TMatrixD F_unit(5, 5);
        F_unit.UnitMatrix();
        P_cov = F_unit * P_cov;
        return kTRUE;
    }
        
    if(writeout) cout << "**** Entered PropagateToPlaneBackward ******" << endl;
    if(writeout) cout<<"norm vector: "<<norm.X()<<" "<<norm.Y()<<" "<<norm.Z()<<endl;
    if(writeout) cout<<"v1 vector: "<<v1.X()<<" "<<v1.Y()<<" "<<v1.Z()<<endl;

    // =====================================================================
    // STEP 1: MAGNET EXIT BOUNDARY CHECK (fPlane2)
    // =====================================================================
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane2[0], -fNorm2, intersect);
    
    if(writeout) cout<<"Will field exit be crossed? "<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<fPlane2[0].X()<<" "<<fPlane2[0].Y()<<" "<<fPlane2[0].Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<-fNorm2.X()<<" "<<-fNorm2.Y()<<" "<<-fNorm2.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
   
    if (crossed)
    {
         if(writeout) cout<< "Particle going upstream to field entrance."<<endl;
        
        // If the destination detector is upstream of the magnet exit, propagate linearly to the exit first
        if ((v1 - particle->GetPosition()).Mag() > (fPlane2[0] - particle->GetPosition()).Mag())
        {
            if(writeout) cout<< "Propagating upstream to field : "<<endl;
			crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane2[0], -fNorm2, intersect);
			if(writeout) cout<<"crossed= "<<crossed<<endl;
			if(writeout) cout<<"Plane: "<<fPlane2[0].X()<<" "<<fPlane2[0].Y()<<" "<<fPlane2[0].Z()<<endl;
			if(writeout) cout<<"Planes norm: "<<-fNorm2.X()<<" "<<-fNorm2.Y()<<" "<<-fNorm2.Z()<<endl;
			if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
			if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
			if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
			
			
			if (fVis)
			{
				TLine* l1 = new TLine(-particle->GetX(), particle->GetZ(), -intersect.X(), intersect.Z());
				l1->Draw();
			}
			
			pos_start = particle->GetPosition();
			step = (intersect - particle->GetPosition()).Mag();
			particle->SetPosition(intersect);
			particle->AddStep(step);
			if(writeout) cout<<"After step= "<<step<< " particle reached field"<< endl;
			if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
			if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;  
				 
			// Linear Covariance Update for the step to the magnet boundary
			pos_end = particle->GetPosition();
			TVector3 pos_diff = pos_end - pos_start;
			TVector3 pos_def_local = TransformGlobalToLocalPlane(pos_diff, v1, v2, v3);
			F_linear.UnitMatrix();
			F_linear(0, 2) = pos_def_local.Z();
			F_linear(1, 3) = pos_def_local.Z();
		    P_cov = F_linear * P_cov * TMatrixD(TMatrixD::kTransposed, F_linear);
			if(writeout) cout<<"P_cov(0,0): "<<P_cov(0,0)<<endl;
		}
	}

    // =====================================================================
    // MAGNETIC FIELD INTERIOR (Runge-Kutta Engine)
    // =====================================================================
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), fPlane1[0], -fNorm1, intersect);
    
    if(writeout) cout<<"Is particle going upstream toward the entrance of the field? "<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<fPlane1[0].X()<<" "<<fPlane1[0].Y()<<" "<<fPlane1[0].Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<-fNorm1.X()<<" "<<-fNorm1.Y()<<" "<<-fNorm1.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
       
    if (crossed)
    {
        if(writeout) cout << "Propagating inside of field using RK4..."<<endl;
        TVector3 tpos = particle->GetPosition();
        
        // If the detector plane resides inside the magnet volume
        if ((v1 - particle->GetPosition()).Mag() < (fPlane1[0] - particle->GetPosition()).Mag())
        {
			
            if(writeout) cout << "Propagating to detector-plane using RK4 .";
           // result = PropagateToPlaneRKKF5Part(particle, v1, v2, v3, F_accumulator);
            result = PropagateToPlaneRKKFAnalytical(particle, v1, v2, v3, F_accumulator);
            
		    P_cov = F_accumulator * P_cov * TMatrixD(TMatrixD::kTransposed, F_accumulator);
		    
			if(writeout) cout<<"Particle position after RK: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
			if(writeout) cout<<"Particle momentum after RK: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
			if(writeout) cout<<"Particle charge after RK: "<<particle->GetCharge()<<endl;
			if(writeout) cout<<"P_cov(0,0): "<<P_cov(0,0)<<endl;
            
            if (fVis)
            {
                TLine* l1 = new TLine(-tpos.X(), tpos.Z(), -particle->GetX(), particle->GetZ());
                l1->Draw();
            }
            

            return result;
        }
        
        // Otherwise, propagate all the way through to the field entrance plane, this never happens, as field goes beyond target.
        if(writeout) cout << "Propagating to entrance of magnetic field. This should not happen!!!";
        //result = PropagateToPlaneRKKF5Part(particle, fPlane1[0], fPlane1[1], fPlane1[2], F_accumulator);
        result = PropagateToPlaneRKKFAnalytical(particle, fPlane1[0], fPlane1[1], fPlane1[2], F_accumulator);
        
		P_cov = F_accumulator * P_cov * TMatrixD(TMatrixD::kTransposed, F_accumulator);
		    
		if(writeout) cout<<"Particle position after RK: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
		if(writeout) cout<<"Particle momentum after RK: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
		if(writeout) cout<<"Particle charge after RK: "<<particle->GetCharge()<<endl;
		if(writeout) cout<<"P_cov(0,0): "<<P_cov(0,0)<<endl;
		
        if (fVis)
        {
            TLine* l1 = new TLine(-tpos.X(), tpos.Z(), -particle->GetX(), particle->GetZ());
            l1->Draw();
        }
        LOG(debug2) << particle->GetX() << ", " << particle->GetY() << ", " << particle->GetZ();
        
        if (!result)
        {
            return result;
        }
    }

    // =====================================================================
    // STEP 3: MAGNET ENTRANCE TO TARGET VERTEXT (Field-Free Region), this doesn't happen
    // =====================================================================
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, -norm, intersect);
    
    if(writeout) cout<<"Magnet entrance to target vetrex? Should not happen, field map goes upstream of the target! "<<endl;
    if(writeout) cout<<"crossed= "<<crossed<<endl;
    if(writeout) cout<<"Plane: "<<v1.X()<<" "<<v1.Y()<<" "<<v1.Z()<<endl;
    if(writeout) cout<<"Planes norm: "<<-norm.X()<<" "<<-norm.Y()<<" "<<-norm.Z()<<endl;
    if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
    if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
    if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;
    if(writeout) cout<<"Intersect point: "<<intersect.X()<<" "<<intersect.Y()<<" "<<intersect.Z()<<endl;
    
    if (crossed)
    {
        LOG(debug2) << "Propagating to end plane. Finish.";
        if (fVis)
        {
            TLine* l1 = new TLine(-particle->GetX(), particle->GetZ(), -intersect.X(), intersect.Z());
            l1->Draw();
        }
        
        pos_start = particle->GetPosition();
        step = (intersect - particle->GetPosition()).Mag();
        particle->SetPosition(intersect);
        particle->AddStep(step);
		if(writeout) cout<<"After step= "<<step<<endl;
		if(writeout) cout<<"Particle position: "<<particle->GetPosition().X()<<" "<<particle->GetPosition().Y()<<" "<<particle->GetPosition().Z()<<endl;
		if(writeout) cout<<"Particle momentum: "<<particle->GetMomentum().X()<<" "<<particle->GetMomentum().Y()<<" "<<particle->GetMomentum().Z()<<endl;
		if(writeout) cout<<"Particle charge: "<<particle->GetCharge()<<endl;           
	   
         
        pos_end = particle->GetPosition();
        TVector3 pos_diff = pos_end - pos_start;
        TVector3 pos_def_local = TransformGlobalToLocalPlane(pos_diff, v1, v2, v3);

        F_linear.UnitMatrix();
        F_linear(0, 2) = pos_def_local.Z();
        F_linear(1, 3) = pos_def_local.Z();
		P_cov = F_linear * P_cov * TMatrixD(TMatrixD::kTransposed, F_linear);
		    
		if(writeout) cout<<"P_cov(0,0): "<<P_cov(0,0)<<endl;

        return kTRUE;
    }
    
    LOG(error) << "!!! Backward Propagation Failed to Intersect Target Plane !!!";
    return kFALSE;
}

Bool_t R3BTPropagator::PropagateToPlaneRKKF5Part(R3BTrackingParticle* particle,
                                                  const TVector3& v1,
                                                  const TVector3& v2,
                                                  const TVector3& v3,
                                                  TMatrixD& F_accumulator)
{
    Int_t nStep = 0;

    Double_t vecRKIn[7];
    Double_t vecOut[7];
    Double_t vecRKShadowIn[7];
    Double_t vecRKShadowCurrentIn[7];
    Double_t vecShadowOut[7];

    TVector3 dist;
    Double_t diff;
    TVector3 intersect;
    Bool_t crossed;
    Bool_t writeout = false;
    //if(abs(particle->GetCharge()) == 6) writeout = true;
    Double_t distance;

    F_accumulator.UnitMatrix();
    
    particle->GetPosition(vecRKIn);
    particle->GetCosines(&vecRKIn[3]);
    Double_t current_q = abs(particle->GetCharge());
    Double_t z_dir_sign = (particle->GetCharge() >= 0.0) ? 1.0 : -1.0;
    
    const TVector3 norm0 = ((v2 - v1).Cross(v3 - v1)).Unit() ;
    TVector3 norm = norm0;
    if(z_dir_sign < 0.) norm = -norm0;
    
    auto* fieldMap = (R3BGladFieldMap*)FairRunAna::Instance()->GetField();
    
    TMatrixD F_micro(5, 5);
    TMatrixD F_temp(5, 5); 

    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
    dist = (particle->GetPosition() - intersect);
    diff = dist.Mag();

    Double_t step = 0.1;
    Double_t length = 0.;
    Double_t res = 10000.;
    Double_t res_old = 10000.;
    Double_t stepsum = 0., lengthsum = 0.;

    while (kTRUE)
    {
        for (Int_t ii = 0; ii < 7; ii++) {
            vecRKShadowIn[ii] = vecRKIn[ii];
        }

        TVector3 pos_before = particle->GetPosition();
        TVector3 mom_before = particle->GetMomentum();
       // Extract local reference state BEFORE step
        TVector3 local_pos_ref_in = TransformGlobalToLocalPlane(pos_before, v1, v2, v3);
        TVector3 local_mom_ref_in = TransformGlobalToLocalPlane(mom_before, v1, v2, v3);

        Double_t tx_ref_in = local_mom_ref_in.X() / local_mom_ref_in.Z();
        Double_t ty_ref_in = local_mom_ref_in.Y() / local_mom_ref_in.Z();
        Double_t qOverP_ref_in = current_q / local_mom_ref_in.Mag();

        if (step > diff) step = diff;

        // Reference Track Propagation (Central Track)
        length = fFairProp->OneStepRungeKutta(particle->GetCharge(), step, vecRKIn, vecOut);

        lengthsum += length;
        stepsum += step;

        for (Int_t ii = 0; ii < 7; ii++) {
            vecRKIn[ii] = vecOut[ii];
        }

        particle->SetPosition(vecOut);
        particle->SetCosines(&vecOut[3]);
        particle->AddStep(length);

        TVector3 pos_after = particle->GetPosition();
        TVector3 mom_after = particle->GetMomentum();
        // Extract local reference state AFTER step
        TVector3 local_pos_ref_out = TransformGlobalToLocalPlane(pos_after, v1, v2, v3);
        TVector3 local_mom_ref_out = TransformGlobalToLocalPlane(mom_after, v1, v2, v3);

        Double_t tx_ref_out = local_mom_ref_out.X() / local_mom_ref_out.Z();
        Double_t ty_ref_out = local_mom_ref_out.Y() / local_mom_ref_out.Z();
        Double_t qOverP_ref_out = current_q / local_mom_ref_out.Mag();

        Double_t state_ref_out[5] = { local_pos_ref_out.X(), local_pos_ref_out.Y(), tx_ref_out, ty_ref_out, qOverP_ref_out };

        // Step perturbations
        Double_t delta_p[5];
        delta_p[0] = 0.005;  // 50 um in x
        delta_p[1] = 0.005;  // 50 um in y
        delta_p[2] = 0.0002; // 0.2 mrad in tx
        delta_p[3] = 0.0002; // 0.2 mrad in ty
        Double_t frac_scale = (current_q > 3.0) ? 0.0005 : 0.0005; 
        delta_p[4] = frac_scale * current_q / TMath::Abs(qOverP_ref_in);

        for (Int_t j = 0; j < 5; j++) {
            if (TMath::Abs(delta_p[j]) < 1.0e-7) delta_p[j] = 1.0e-5;
        }

        // Reset matrix without re-allocating
        F_micro.Zero();

        // Loop over 5 shadow tracks
        for (Int_t j = 0; j < 5; j++) {
            Double_t x_pert  = local_pos_ref_in.X() + (j == 0 ? delta_p[0] : 0.0);
            Double_t y_pert  = local_pos_ref_in.Y() + (j == 1 ? delta_p[1] : 0.0);
            Double_t tx_pert = tx_ref_in           + (j == 2 ? delta_p[2] : 0.0);
            Double_t ty_pert = ty_ref_in           + (j == 3 ? delta_p[3] : 0.0);
            Double_t qp_pert = qOverP_ref_in       + (j == 4 ? delta_p[4] : 0.0);

            TVector3 local_pos_pert(x_pert, y_pert, local_pos_ref_in.Z());
            TVector3 global_pos_pert = TransformLocalToGlobalPlane(local_pos_pert, v1, v2, v3);
            Double_t z_dir_sign_local = (local_mom_ref_in.Z() >= 0.0) ? 1.0 : -1.0;
            TVector3 local_dir_pert(tx_pert * z_dir_sign_local, ty_pert * z_dir_sign_local, z_dir_sign_local);
            TVector3 global_dir_pert = TransformLocalToGlobalPlane(local_dir_pert, v1, v2, v3).Unit();

            Double_t p_mag_pert = current_q / qp_pert;

            vecRKShadowCurrentIn[0] = global_pos_pert.X();
            vecRKShadowCurrentIn[1] = global_pos_pert.Y();
            vecRKShadowCurrentIn[2] = global_pos_pert.Z();
            vecRKShadowCurrentIn[3] = global_dir_pert.X();
            vecRKShadowCurrentIn[4] = global_dir_pert.Y();
            vecRKShadowCurrentIn[5] = global_dir_pert.Z();
            vecRKShadowCurrentIn[6] = p_mag_pert;

            // Numerical integration
            fFairProp->OneStepRungeKutta(particle->GetCharge(), step, vecRKShadowCurrentIn, vecShadowOut);

            TVector3 global_pos_shadow_out(vecShadowOut[0], vecShadowOut[1], vecShadowOut[2]);
            TVector3 local_pos_shadow_out = TransformGlobalToLocalPlane(global_pos_shadow_out, v1, v2, v3);

            TVector3 global_dir_shadow_out(vecShadowOut[3], vecShadowOut[4], vecShadowOut[5]);
            TVector3 local_dir_shadow_out = TransformGlobalToLocalPlane(global_dir_shadow_out, v1, v2, v3);

            Double_t tx_shadow_out = local_dir_shadow_out.X() / local_dir_shadow_out.Z();
            Double_t ty_shadow_out = local_dir_shadow_out.Y() / local_dir_shadow_out.Z();
            Double_t qp_shadow_out = current_q / vecShadowOut[6];

            Double_t state_shadow_out[5] = { local_pos_shadow_out.X(), local_pos_shadow_out.Y(), tx_shadow_out, ty_shadow_out, qp_shadow_out };

            for (Int_t i = 0; i < 5; i++) {
                F_micro(i, j) = (state_shadow_out[i] - state_ref_out[i]) / delta_p[j];
            }
        }

        if (writeout) {
            Double_t det = F_micro.Determinant();
            if (TMath::Abs(det - 1.0) > 0.5) {
                cout << "WARNING PropagateToPlaneRKKF5Part: Unstable F_micro! Det = " << det << endl;
            }
        }
        if(writeout)
        {
			for(int i=0;i<5;i++)
			{
				for(int j=0;j<5;j++)
				{
					cout<<lengthsum<<", "<<i<<", "<<j<<", "<<F_micro(i,j)<<endl;
				}
			}
		}
        
        // Accumulate matrix (in-place optimized multiplication)
        F_temp.Mult(F_micro, F_accumulator);
        F_accumulator = F_temp;

        nStep += 1;
        
        crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
        dist = (particle->GetPosition() - intersect);
        distance = dist.Mag();
        res = distance;

        if (res < 0.1 || res > res_old)
        {
            break;
        }
        else
        {
            res_old = res;
            
            // Step size calculation
            TVector3 pos = particle->GetPosition();
            Double_t field = fieldMap->GetBy(pos.X(), pos.Y(), pos.Z());
            Double_t abs_field = TMath::Abs(field);
            
            Double_t max_step = 10.0; 
            Double_t min_step = 0.5;  

            if (abs_field > 0.01) {
                step = 20.0 / abs_field; 
            } else {
                step = max_step; 
            }
            
            if (step > distance) {
				step = distance/2.; 
            }
            
            if (step > max_step) step = max_step;
            if (step < min_step) step = min_step;
            
        }

        if (nStep > 100000) {
            return kFALSE;
        }
    }

    return kTRUE;
}

Bool_t R3BTPropagator::PropagateToPlaneRKKFAnalytical(R3BTrackingParticle* particle,
                                                     const TVector3& v1,
                                                     const TVector3& v2,
                                                     const TVector3& v3,
                                                     TMatrixD& F_accumulator)
{
    Int_t nStep = 0;

    Double_t vecRKIn[7];
    Double_t vecOut[7];

    TVector3 dist;
    Double_t diff;
    TVector3 intersect;
    Bool_t crossed;
    Bool_t writeout = false;
    Double_t distance;

    // Unit conversion: q * (v x B) * ds in GeV/c when p in GeV/c, B in kGauss, ds in cm
    // For field map in kGauss (as is GladFieldMap)
    constexpr Double_t kAlphaB = 0.000299792458;

    F_accumulator.UnitMatrix();

    particle->GetPosition(vecRKIn);
    particle->GetCosines(&vecRKIn[3]);

    const Double_t q_prop = particle->GetCharge();
    const Double_t current_q = TMath::Abs(q_prop);
    const Double_t z_dir_sign = (q_prop >= 0.0) ? 1.0 : -1.0;

    // Local orthonormal plane basis (consistent with TransformGlobalToLocalPlane / TransformLocalToGlobalPlane)
    const TVector3 localX = (v2 - v3).Unit();
    const TVector3 localZ = ((v2 - v1).Cross(v3 - v1)).Unit();
    const TVector3 localY = localZ.Cross(localX);

    TVector3 norm = localZ;
    if (z_dir_sign < 0.0) norm = -localZ;

    auto* fieldMap = (R3BGladFieldMap*)FairRunAna::Instance()->GetField();

    TMatrixD F_micro(5, 5);
    TMatrixD F_temp(5, 5);

    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
    dist = (particle->GetPosition() - intersect);
    diff = dist.Mag();

    Double_t step = 0.1;
    Double_t length = 0.;
    Double_t res = 10000.;
    Double_t res_old = 10000.;
    Double_t stepsum = 0., lengthsum = 0.;

    while (kTRUE)
    {
        const TVector3 pos_before = particle->GetPosition();
        const TVector3 mom_before = particle->GetMomentum();

        // Local state BEFORE step: (x, y, tx, ty, q/p)
        const TVector3 local_mom_ref_in = TransformGlobalToLocalPlane(mom_before, v1, v2, v3);
        const Double_t pz_in = local_mom_ref_in.Z();
        if (TMath::Abs(pz_in) < 1.0e-12) return kFALSE;

        const Double_t tx_in = local_mom_ref_in.X() / pz_in;
        const Double_t ty_in = local_mom_ref_in.Y() / pz_in;
        const Double_t p_in = local_mom_ref_in.Mag();
        const Double_t qp_in = (p_in > 1.0e-12) ? (current_q / p_in) : 0.0;

        const Double_t s_z = (pz_in >= 0.0) ? 1.0 : -1.0;
        const Double_t g2 = tx_in * tx_in + ty_in * ty_in + 1.0;
        const Double_t g = TMath::Sqrt(g2);
        const Double_t g3 = g2 * g;

        if (step > diff) step = diff;

        // 1. Reference Track Propagation (Central Track)
        length = fFairProp->OneStepRungeKutta(q_prop, step, vecRKIn, vecOut);

        lengthsum += length;
        stepsum += step;

        for (Int_t ii = 0; ii < 7; ii++) {
            vecRKIn[ii] = vecOut[ii];
        }

        particle->SetPosition(vecOut);
        particle->SetCosines(&vecOut[3]);
        particle->AddStep(length);

        const TVector3 pos_after = particle->GetPosition();
        const TVector3 mom_after = particle->GetMomentum();
        const TVector3 local_mom_ref_out = TransformGlobalToLocalPlane(mom_after, v1, v2, v3);
        const Double_t pz_out = local_mom_ref_out.Z();
        const Double_t p_out = local_mom_ref_out.Mag();

        // 2. Analytical Micro-Step Jacobian F_micro (5x5)
        F_micro.Zero();

        // Position rows (0: x_loc, 1: y_loc)
        F_micro(0, 0) = 1.0;
        F_micro(1, 1) = 1.0;

        // Local direction cosines: u_loc = s_z / g * (tx, ty, 1)
        const Double_t du_x_dtx = s_z * (ty_in * ty_in + 1.0) / g3;
        const Double_t du_x_dty = -s_z * tx_in * ty_in / g3;
        const Double_t du_y_dtx = du_x_dty;
        const Double_t du_y_dty = s_z * (tx_in * tx_in + 1.0) / g3;

        F_micro(0, 2) = length * du_x_dtx;
        F_micro(0, 3) = length * du_x_dty;
        F_micro(1, 2) = length * du_y_dtx;
        F_micro(1, 3) = length * du_y_dty;

        // Magnetic field at midpoint
        const TVector3 pos_mid = 0.5 * (pos_before + pos_after);
        const TVector3 b_field(
            fieldMap->GetBx(pos_mid.X(), pos_mid.Y(), pos_mid.Z()),
            fieldMap->GetBy(pos_mid.X(), pos_mid.Y(), pos_mid.Z()),
            fieldMap->GetBz(pos_mid.X(), pos_mid.Y(), pos_mid.Z())
        );

        // Unit direction vector in global frame
        const Double_t ux_loc = s_z * tx_in / g;
        const Double_t uy_loc = s_z * ty_in / g;
        const Double_t uz_loc = s_z / g;
        const TVector3 u_glob = ux_loc * localX + uy_loc * localY + uz_loc * localZ;

        // Lorentz impulse over step: dp_glob = kAlphaB * q_prop * length * (u_glob x b_field)
        const TVector3 dp_glob = (kAlphaB * q_prop * length) * (u_glob.Cross(b_field));
        const Double_t dpx = dp_glob.Dot(localX);
        const Double_t dpy = dp_glob.Dot(localY);
        const Double_t dpz = dp_glob.Dot(localZ);

        const Double_t px_in = local_mom_ref_in.X();
        const Double_t py_in = local_mom_ref_in.Y();

        const Double_t px_est = px_in + dpx;
        const Double_t py_est = py_in + dpy;
        const Double_t pz_est = (TMath::Abs(pz_in + dpz) > 1.0e-12) ? (pz_in + dpz) : pz_in;
        const Double_t inv_pz_est = 1.0 / pz_est;
        const Double_t inv_pz_est2 = inv_pz_est * inv_pz_est;
        
        // Spatial field gradients at midpoint along localX and localY (central difference)
        const Double_t delta_b = 0.1; // cm
        const Double_t inv_2delta_b = 1.0 / (2.0 * delta_b);

        const TVector3 pos_xp = pos_mid + delta_b * localX;
        const TVector3 pos_xm = pos_mid - delta_b * localX;
        const TVector3 pos_yp = pos_mid + delta_b * localY;
        const TVector3 pos_ym = pos_mid - delta_b * localY;

        const TVector3 dB_dxloc = inv_2delta_b * TVector3(
            fieldMap->GetBx(pos_xp.X(), pos_xp.Y(), pos_xp.Z()) - fieldMap->GetBx(pos_xm.X(), pos_xm.Y(), pos_xm.Z()),
            fieldMap->GetBy(pos_xp.X(), pos_xp.Y(), pos_xp.Z()) - fieldMap->GetBy(pos_xm.X(), pos_xm.Y(), pos_xm.Z()),
            fieldMap->GetBz(pos_xp.X(), pos_xp.Y(), pos_xp.Z()) - fieldMap->GetBz(pos_xm.X(), pos_xm.Y(), pos_xm.Z())
        );

        const TVector3 dB_dyloc = inv_2delta_b * TVector3(
            fieldMap->GetBx(pos_yp.X(), pos_yp.Y(), pos_yp.Z()) - fieldMap->GetBx(pos_ym.X(), pos_ym.Y(), pos_ym.Z()),
            fieldMap->GetBy(pos_yp.X(), pos_yp.Y(), pos_yp.Z()) - fieldMap->GetBy(pos_ym.X(), pos_ym.Y(), pos_ym.Z()),
            fieldMap->GetBz(pos_yp.X(), pos_yp.Y(), pos_yp.Z()) - fieldMap->GetBz(pos_ym.X(), pos_ym.Y(), pos_ym.Z())
        );

        // Derivatives of Lorentz impulse dp_glob with respect to x_loc and y_loc
        const Double_t lor_factor = kAlphaB * q_prop * length;
        const TVector3 ddp_dxloc = lor_factor * (u_glob.Cross(dB_dxloc));
        const TVector3 ddp_dyloc = lor_factor * (u_glob.Cross(dB_dyloc));

        const Double_t ddpx_dx = ddp_dxloc.Dot(localX);
        const Double_t ddpy_dx = ddp_dxloc.Dot(localY);
        const Double_t ddpz_dx = ddp_dxloc.Dot(localZ);

        const Double_t ddpx_dy = ddp_dyloc.Dot(localX);
        const Double_t ddpy_dy = ddp_dyloc.Dot(localY);
        const Double_t ddpz_dy = ddp_dyloc.Dot(localZ);

        // Column 0: derivatives with respect to x_loc
        F_micro(2, 0) = (ddpx_dx * pz_est - px_est * ddpz_dx) * inv_pz_est2;
        F_micro(3, 0) = (ddpy_dx * pz_est - py_est * ddpz_dx) * inv_pz_est2;
        F_micro(0, 0) = 1.0 + 0.5 * length * (du_x_dtx * F_micro(2, 0) + du_x_dty * F_micro(3, 0));
        F_micro(1, 0) =       0.5 * length * (du_y_dtx * F_micro(2, 0) + du_y_dty * F_micro(3, 0));

        // Column 1: derivatives with respect to y_loc
        F_micro(2, 1) = (ddpx_dy * pz_est - px_est * ddpz_dy) * inv_pz_est2;
        F_micro(3, 1) = (ddpy_dy * pz_est - py_est * ddpz_dy) * inv_pz_est2;
        F_micro(0, 1) =       0.5 * length * (du_x_dtx * F_micro(2, 1) + du_x_dty * F_micro(3, 1));
        F_micro(1, 1) = 1.0 + 0.5 * length * (du_y_dtx * F_micro(2, 1) + du_y_dty * F_micro(3, 1));

        // Partial derivatives of u_glob with respect to tx_in and ty_in
        // Note: p_in is held constant when perturbing tx_in or ty_in!
        const TVector3 du_glob_dtx = du_x_dtx * localX + du_y_dtx * localY + (-s_z * tx_in / g3) * localZ;
        const TVector3 du_glob_dty = du_x_dty * localX + du_y_dty * localY + (-s_z * ty_in / g3) * localZ;

        // Both p_in * u_glob AND dp_glob depend on u_glob:
        const TVector3 dp_est_glob_dtx = p_in * du_glob_dtx + (kAlphaB * q_prop * length) * (du_glob_dtx.Cross(b_field));
        const TVector3 dp_est_glob_dty = p_in * du_glob_dty + (kAlphaB * q_prop * length) * (du_glob_dty.Cross(b_field));

        const Double_t dpx_est_dtx = dp_est_glob_dtx.Dot(localX);
        const Double_t dpy_est_dtx = dp_est_glob_dtx.Dot(localY);
        const Double_t dpz_est_dtx = dp_est_glob_dtx.Dot(localZ);

        const Double_t dpx_est_dty = dp_est_glob_dty.Dot(localX);
        const Double_t dpy_est_dty = dp_est_glob_dty.Dot(localY);
        const Double_t dpz_est_dty = dp_est_glob_dty.Dot(localZ);

        // Row 2: tx_out derivatives
        F_micro(2, 2) = (dpx_est_dtx * pz_est - px_est * dpz_est_dtx) * inv_pz_est2;
        F_micro(2, 3) = (dpx_est_dty * pz_est - px_est * dpz_est_dty) * inv_pz_est2;

        // Row 3: ty_out derivatives
        F_micro(3, 2) = (dpy_est_dtx * pz_est - py_est * dpz_est_dtx) * inv_pz_est2;
        F_micro(3, 3) = (dpy_est_dty * pz_est - py_est * dpz_est_dty) * inv_pz_est2;

        // Column 4: derivatives with respect to kappa = q / p
        // dp_glob does NOT depend on kappa; only p_in = current_q / kappa scales as 1/kappa:
        if (TMath::Abs(qp_in) > 1.0e-12) {
            const Double_t inv_qp = 1.0 / qp_in;
            F_micro(2, 4) = inv_qp * (pz_in * dpx - px_in * dpz) * inv_pz_est2;
            F_micro(3, 4) = inv_qp * (pz_in * dpy - py_in * dpz) * inv_pz_est2;

            // Midpoint curvature shift in position (x_out, y_out) due to d(tx), d(ty)
            F_micro(0, 4) = 0.5 * length * (du_x_dtx * F_micro(2, 4) + du_x_dty * F_micro(3, 4));
            F_micro(1, 4) = 0.5 * length * (du_y_dtx * F_micro(2, 4) + du_y_dty * F_micro(3, 4));
        }
        
        // Row 4: (q/p)_out derivatives
        const Double_t p_ratio = (p_out > 1.0e-12) ? (p_in / p_out) : 1.0;
        F_micro(4, 4) = p_ratio;
		
        if (writeout) {
            Double_t det = F_micro.Determinant();
            if (TMath::Abs(det - 1.0) > 0.5) {
                cout << "WARNING PropagateToPlaneRKAnalytical: Unstable F_micro! Det = " << det << endl;
            }
        }
        
        if(writeout)
        {
			for(int i=0;i<5;i++)
			{
				for(int j=0;j<5;j++)
				{
					cout<<lengthsum<<", "<<i<<", "<<j<<", "<<F_micro(i,j)<<endl;
				}
			}
		}

        // Accumulate matrix (in-place optimized multiplication)
        F_temp.Mult(F_micro, F_accumulator);
        F_accumulator = F_temp;

        nStep += 1;

        crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
        dist = (particle->GetPosition() - intersect);
        distance = dist.Mag();
        res = distance;

        if (res < 0.1 || res > res_old)
        {
            break;
        }
        else
        {
            res_old = res;

            // Step size calculation
            TVector3 pos = particle->GetPosition();
            Double_t field = fieldMap->GetBy(pos.X(), pos.Y(), pos.Z());
            Double_t abs_field = TMath::Abs(field);

            Double_t max_step = 10.0;
            Double_t min_step = 0.5;

            if (abs_field > 0.01) {
                step = 20.0 / abs_field;
            } else {
                step = max_step;
            }

            if (step > distance) {
                step = distance / 2.;
            }

            if (step > max_step) step = max_step;
            if (step < min_step) step = min_step;
        }

        if (nStep > 100000) {
            return kFALSE;
        }
    }

    return kTRUE;
}

Bool_t R3BTPropagator::PropagateToPlaneRK(R3BTrackingParticle* particle,
                                          const TVector3& v1,
                                          const TVector3& v2,
                                          const TVector3& v3)
{
    Int_t nStep = 0;

    Double_t vecRKIn[7];
    Double_t vecTemp[7];
    Double_t vecOut[7];
    TVector3 dist;
    Double_t diff;
    TVector3 intersect;
    Bool_t crossed;
    Double_t distance;

    particle->GetPosition(vecRKIn);

    // cout<<"In R3BTPropagator::PropagateToPlaneRK: "<<endl;
    // particle->GetPosition().Print();

    particle->GetCosines(&vecRKIn[3]);

    TVector3 norm = ((v2 - v1).Cross(v3 - v1)).Unit();

    // dist = particle->GetPosition() - v1;
    // diff = dist.Dot(norm);
    crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
    dist = (particle->GetPosition() - intersect);
    diff = dist.Mag();
    // cout << "diff: " << diff << endl;

    // Double_t step = TMath::Abs(diff) / 400.;// / 100.;
    Double_t step = 0.1;
    Double_t length = 0.;
    Double_t res = 10000.;
    Double_t res_old = 10000.;

    // cout << "Step: " << step << endl;
    while (kTRUE)
    {

        //  cout<<"TEST0: "<<particle->GetPosition().Z()<<", "<<step<<"; "<<diff<<endl;

        if (step > diff)
            step = diff;
        length = fFairProp->OneStepRungeKutta(particle->GetCharge(), step, vecRKIn, vecOut);
        // length = length / 100.;
        // cout << "Length: " << length << endl;

        for (Int_t ii = 0; ii < 7; ii++)
        {
            vecRKIn[ii] = vecOut[ii];
        }

        particle->SetPosition(vecOut);
        particle->SetCosines(&vecOut[3]);
        particle->AddStep(length);
        
        
        //   particle->GetPosition().Print();

        nStep += 1;

        // dist = particle->GetPosition() - v1;
        // distance = (TVector3(dist.X() * norm.X(), dist.Y() * norm.Y(), dist.Z() * norm.Z())).Mag();

        crossed = LineIntersectPlane(particle->GetPosition(), particle->GetMomentum(), v1, norm, intersect);
        // cout<<"In propagatRK intersect/v1/particle: "<<endl;
        // intersect.Print();
        // v1.Print();
        // particle->GetPosition().Print();

        dist = (particle->GetPosition() - intersect);
        distance = dist.Mag();
        // cout<<"Distance: "<<distance<<endl;
        // dist.Print();

        res = TMath::Abs(distance); // / diff);

        if (res < 0.1 || res > res_old)
        {

            // cout << "break############" << endl;
            // cout << "Res: " << res << "  " << res_old << "  " << nStep << "  " << distance << endl;
            // cout<<"Intersection point: "<<intersect.X()<<", "<<intersect.Y()<<", "<<intersect.Z()<<endl;

            break;
        }
        else
        {
            res_old = res;

            // step = 1.;

            TVector3 pos = particle->GetPosition();
            Double_t field = ((R3BGladFieldMap*)FairRunAna::Instance()->GetField())->GetBy(pos.X(), pos.Y(), pos.Z());

            // particle->GetPosition().Print();
            // cout<<"By: "<<field<<endl;

            step = 20. / TMath::Abs(field); // 20.
            // if(step < 0.1) step = 0.1;

            //  cout << "x: " << pos.X() << " y: " << pos.Y() << " z: " << pos.Z() <<
            // " Field:" << field << " step from Bfield: " << 10./ TMath::Abs(field) << endl;

            //    cout <<  pos.X()<<" " <<  pos.Y()<<" " << pos.Z()<<" " << field <<  endl;

            if (step > TMath::Abs(distance))
            {
                step = TMath::Abs(distance) / 2.;
            }
            if (step > 50.) // 20
            {
                step = 50.; // 20
            }
            /*
            if (step < 0.2) //0.1
            {
                step = 0.2; //0.1
            }
            * */
            if (TMath::Abs(distance) < 0.25) // 0.1
            {
                step = TMath::Abs(distance); // 0.1
            }
            //   step = 0.1;

            //  cout<<"Step final: "<<step<<endl;

            //  cout<<"TEST1: "<<particle->GetPosition().Z()<<", "<<step<<"; "<<diff<<endl;
        }

        if (nStep > 100000)
        {
            return kFALSE;
        }
    }

    return kTRUE;
}


Bool_t R3BTPropagator::LineIntersectPlane(const TVector3& pos,
                                          const TVector3& mom,
                                          const TVector3& v1,
                                          const TVector3& normal,
                                          TVector3& intersect)
{
    TVector3 delta = v1 - pos;
    Double_t pn = mom.Dot(normal);
    if (pn == 0)// particle is moving perfectly paralel to the plane, and will not intercept it
    {
        return kFALSE;
    }
    Double_t t = delta.Dot(normal) / pn;
    if (t < 0)// particle has already passed through plane
    {
        return kFALSE;
    }
    else// particle will hit the plane at intersect position
    {
        intersect = pos + mom * t;
    }
    return kTRUE;
}
TVector3 R3BTPropagator::TransformGlobalToLocalPlane(const TVector3& globalVector,
                                                     const TVector3& v1,
                                                     const TVector3& v2,
                                                     const TVector3& v3)
{
    // 1. Define the local axis unit vectors of the target plane based on its 3 geometry points
    // Local X-axis: pointing along the direction from v1 to v2
    TVector3 localX = (v2 - v3).Unit();
    
    // Local Z-axis (Normal vector): perpendicular to the plane surface
    TVector3 localZ = ((v2 - v1).Cross(v3 - v1)).Unit();
    
    // Local Y-axis: mutually perpendicular to close the right-handed coordinate system
    TVector3 localY = localZ.Cross(localX);

    // 2. Project the global displacement vector onto these local axes using dot products
    Double_t localDx = globalVector.Dot(localX);
    Double_t localDy = globalVector.Dot(localY);
    Double_t localDz = globalVector.Dot(localZ);

    // Return the vector converted into the detector's local frame coordinates
    return TVector3(localDx, localDy, localDz);
}
TVector3 R3BTPropagator::TransformLocalToGlobalPlane(const TVector3& localVector,
                                                     const TVector3& v1,
                                                     const TVector3& v2,
                                                     const TVector3& v3)
{
    // 1. Define the  local axis unit vectors of the target plane
    // Local X-axis: pointing along the direction from v1 to v2
    TVector3 localX = (v2 - v3).Unit();
    
    // Local Z-axis (Normal vector): perpendicular to the plane surface
    TVector3 localZ = ((v2 - v1).Cross(v3 - v1)).Unit();
    
    // Local Y-axis: mutually perpendicular to close the right-handed coordinate system
    TVector3 localY = localZ.Cross(localX);

    // 2. Reconstruct the global vector by scaling the basis vectors by the local components
    TVector3 globalVector = localVector.X() * localX + 
                            localVector.Y() * localY + 
                            localVector.Z() * localZ;

    return globalVector;
}
ClassImp(R3BTPropagator)
