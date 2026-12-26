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

#include <FairLogger.h>
#include <FairRootManager.h>
#include <FairRunAna.h>
#include <FairRuntimeDb.h>

#include "R3BCalifaCrystalCal2Cluster.h"
#include "R3BCalifaCrystalCalData.h"
#include "R3BCalifaGeometry.h"
#include "R3BCalifaMappingPar.h"
#include "R3BLogger.h"
#include "R3BTGeoPar.h"

#include <TClonesArray.h>
#include <TMath.h>
#include <TObjArray.h>
#include <TRandom.h>
#include <TVector3.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

using namespace std;

struct califa_candidate
{
    Int_t motherId;
    vector<uint16_t> crystalList;
    Double_t energy;
    Double_t ns;
    Double_t nf;
    Double_t theta;
    Double_t phi;
    ULong64_t time;
};

void R3BCalifaCrystalCal2Cluster::SetRectangularWindow(Float_t thetaL, Float_t phiL)
{
    fWindowAlg = "Rectangular";

    fThetaLimit = thetaL;
    fPhiLimit = phiL;
};

void R3BCalifaCrystalCal2Cluster::SetRoundWindow(Double_t window)
{
    fWindowAlg = "Round";
    fRoundWindow = window;
};

bool R3BCalifaCrystalCal2Cluster::InsideClusterWindow(TVector3 mother, TVector3 crystal)
{

    if (fWindowAlg == "Round")
        return mother.Angle(crystal) <= fRoundWindow;

    if (fWindowAlg == "Rectangular")
        return (abs(mother.Theta() - crystal.Theta()) < fThetaLimit) && (abs(mother.DeltaPhi(crystal)) < fPhiLimit);

    else
        return 0;
}

void addCrystal2Cluster(califa_candidate& cluster, const R3BCalifaCrystalCalData* crystalCal)
{
    cluster.energy += crystalCal->GetEnergy();
    cluster.ns += crystalCal->GetNs();
    cluster.nf += crystalCal->GetNf();
    cluster.crystalList.push_back(crystalCal->GetCrystalId());
}

R3BCalifaCrystalCal2Cluster::R3BCalifaCrystalCal2Cluster()
    : FairTask("R3BCalifaCrystalCal2Cluster")
{
}

R3BCalifaCrystalCal2Cluster::~R3BCalifaCrystalCal2Cluster()
{
    R3BLOG(debug1, "");
    if (fCalifaClusterData)
        delete fCalifaClusterData;
}

void R3BCalifaCrystalCal2Cluster::SetParContainers()
{
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fCalifaGeoPar = dynamic_cast<R3BTGeoPar*>(rtdb->getContainer("CalifaGeoPar"));
    fTargetGeoPar = dynamic_cast<R3BTGeoPar*>(rtdb->getContainer("TargetGeoPar"));

    if (!fCalifaGeoPar)
    {
        R3BLOG_IF(warn, !fCalifaGeoPar, "Could not get access to CalifaGeoPar container. Setting nominal position.");
        fCalifaPos.SetXYZ(0.0, 0.0, 0.0);
    }
    else
    {
        R3BLOG(info, "Container CalifaGeoPar found.");
    }

    if (!fTargetGeoPar)
    {
        R3BLOG_IF(warn, !fTargetGeoPar, "Could not get access to TargetGeoPar container. Setting nominal position.");
        fTargetPos.SetXYZ(0.0, 0.0, 0.0);
    }
    else
    {
        R3BLOG(info, "Container TargetGeoPar found.");
    }

    return;
}

void R3BCalifaCrystalCal2Cluster::SetParameter()
{
    if (fCalifaGeoPar)
    {
        fCalifaPos.SetXYZ(fCalifaGeoPar->GetPosX(), fCalifaGeoPar->GetPosY(), fCalifaGeoPar->GetPosZ());
    }

    if (fTargetGeoPar)
    {
        fTargetPos.SetXYZ(fTargetGeoPar->GetPosX(), fTargetGeoPar->GetPosY(), fTargetGeoPar->GetPosZ());
    }

    LOG(info) << "Califa position : X = " << fCalifaPos.X() << " Y = " << fCalifaPos.Y() << " Z = " << fCalifaPos.Z();
    LOG(info) << "Target position : X = " << fTargetPos.X() << " Y = " << fTargetPos.Y() << " Z = " << fTargetPos.Z();
}

InitStatus R3BCalifaCrystalCal2Cluster::Init()
{
    R3BLOG(info, "");
    assert(!fCalifaClusterData); // in case someone calls Init() twice.

    auto* rootman = FairRootManager::Instance();
    R3BLOG_IF(fatal, !rootman, "FairRootManager not found");

    fCrystalCalData = dynamic_cast<TClonesArray*>(rootman->GetObject("CalifaCrystalCalData"));

    fCalifaClusterData = new TClonesArray("R3BCalifaClusterData");
    rootman->Register("CalifaClusterData", "CALIFA Cluster", fCalifaClusterData, !fOnline);

    // Load parameters
    SetParameter();

    fSimGeometry = R3BCalifaGeometry::Instance()->IsSimulation();
    if (!fSimGeometry)
    {
        R3BCalifaGeometry::Instance()->Init(fGeometryVersion);
    }
    fTotalCrystals = R3BCalifaGeometry::Instance()->GetNbCrystals() / 2;
    R3BLOG(info, "Working on " << (fSimGeometry ? "a simulation" : "an analysis") << " framework");
    R3BLOG_IF(info,
              !fSimulation && !fSimGeometry,
              "Barrel in " << (R3BCalifaGeometry::Instance()->IsBarrelInProtonRange() ? "proton" : "gamma")
                           << " range for the geometry version " << R3BCalifaGeometry::Instance()->GetGeoVersion());
    SetReferencePoint();

    // Default value: 31 MeV, in [MeV] for simulation data and in [keV] for experimental data
    const bool isSimulation = fSimulation || fSimGeometry;
    if (fProtonClusterThreshold <= 0.)
    {
        fProtonClusterThreshold = isSimulation ? 31. : 31000.;
    }
    R3BLOG(info, "Threshold for proton clusters: " << fProtonClusterThreshold << (isSimulation ? " MeV" : " keV"));

    if (fRand)
    {
        R3BLOG_IF(fatal, !fHistoFile, "Randomization file not found");

        fAngularDistributions = new TH2F*[fTotalCrystals];
        for (auto i = 0; i < fTotalCrystals; i++)
        {
            std::string name = "distributionCrystalID_" + std::to_string(i + 1);
            fHistoFile->GetObject(name.c_str(), fAngularDistributions[i]);
        }
    }
    return kSUCCESS;
}

InitStatus R3BCalifaCrystalCal2Cluster::ReInit()
{
    SetParContainers();
    SetParameter();
    SetReferencePoint();
    return kSUCCESS;
}

void R3BCalifaCrystalCal2Cluster::SetReferencePoint()
{
    // In the simulation the position of CALIFA is already included in the geometry
    const auto posCor = fSimGeometry ? fTargetPos : fTargetPos - fCalifaPos;
    R3BCalifaGeometry::Instance()->SetReferencePoint(posCor);
    R3BLOG(info, "Position correction: X = " << posCor.X() << " Y = " << posCor.Y() << " Z = " << posCor.Z());
}

std::vector<R3BCalifaCrystalCal2Cluster::SelectedReading> R3BCalifaCrystalCal2Cluster::SelectReadings() const
{
    // The preamplifiers of iPhos and CEPA have two outputs with different gain, so these crystals can have two
    // readings in the same event: gamma range (id) and proton range (id + fTotalCrystals).
    // The crystals of the barrel have only one, in the range selected for the experiment.
    struct Readings
    {
        R3BCalifaCrystalCalData* gamma = nullptr;
        R3BCalifaCrystalCalData* proton = nullptr;
    };
    std::map<int, Readings> crystals;

    const auto nHits = fCrystalCalData->GetEntriesFast();
    for (auto i = 0; i < nHits; i++)
    {
        auto* hit = dynamic_cast<R3BCalifaCrystalCalData*>(fCrystalCalData->At(i));
        const int id = hit->GetCrystalId();
        const bool isProtonRange = id > fTotalCrystals;
        auto& crystal = crystals[isProtonRange ? id - fTotalCrystals : id];
        auto& reading = isProtonRange ? crystal.proton : crystal.gamma;
        if (!reading || hit->GetEnergy() > reading->GetEnergy())
        {
            reading = hit;
        }
    }

    // In the experimental data the ids of the barrel are the same for both ranges, so it depends on the campaign. In
    // the simulation the barrel in proton range has the ids of the proton range
    const bool isBarrelInProtonRange =
        !fSimulation && !fSimGeometry && R3BCalifaGeometry::Instance()->IsBarrelInProtonRange();

    std::vector<SelectedReading> selected;
    for (const auto& [id, crystal] : crystals)
    {
        auto* hit = crystal.gamma ? crystal.gamma : crystal.proton;

        // Crystals with two readings: the gamma range is used if it is not saturated, since it has better resolution,
        // and the proton range otherwise. GetCalEnergy() is NaN for saturated signals, while GetEnergy() gives then the
        // energy from the ToT, which is zero in the proton range if the ToT is not calibrated. So, if both ranges are
        // saturated, the ToT of the proton range is used if it is calibrated and if not the one of the gamma range
        if (crystal.gamma && crystal.proton && !(crystal.gamma->GetCalEnergy() > 0.) &&
            crystal.proton->GetEnergy() > 0.)
        {
            hit = crystal.proton;
        }

        // Complete saturation: the proton range is saturated, or there is no other way to know the energy. A crystal of
        // the barrel saturated in gamma range is not included if it has ToT, since that is the way to measure the
        // energy of the protons there
        const bool isProtonSaturated = crystal.proton
                                           ? std::isnan(crystal.proton->GetCalEnergy())
                                           : isBarrelInProtonRange && id <= R3BCalifaGeometry::GetNbBarrelCrystals();
        const bool isSaturated = std::isnan(hit->GetCalEnergy()) && (isProtonSaturated || !(hit->GetEnergy() > 0.));
        if (isSaturated || hit->GetEnergy() >= fCrystalThreshold)
        {
            selected.push_back({ hit, isSaturated });
        }
    }

    // The saturated crystals without energy from the ToT are the last ones
    std::stable_sort(selected.begin(),
                     selected.end(),
                     [](const SelectedReading& a, const SelectedReading& b)
                     { return a.hit->GetEnergy() > b.hit->GetEnergy(); });
    return selected;
}

void R3BCalifaCrystalCal2Cluster::Exec(Option_t* /*opt*/)
{
    Reset();

    auto numCrystalHits = fCrystalCalData->GetEntriesFast();

    if (numCrystalHits == 0)
        return;

    R3BLOG(debug1, "Crystal hits at start:" << numCrystalHits);

    // One reading per crystal, sorted by energy
    const auto crystals = SelectReadings();
    std::vector<bool> isUsed(crystals.size(), false);

    for (size_t i = 0; i < crystals.size(); i++)
    {
        if (isUsed[i])
            continue;

        // The crystal with the highest energy that is still free defines the type, the time and the angles
        const auto* mother = crystals[i].hit;
        const bool isProton = mother->GetEnergy() >= fProtonClusterThreshold;
        bool isSaturated = crystals[i].isSaturated;
        if (!isSaturated && !isProton && !(mother->GetEnergy() >= fGammaClusterThreshold))
            continue;

        const int motherId = mother->GetCrystalId();
        const TVector3 mother_angles = R3BCalifaGeometry::Instance()->GetAngles(motherId);

        califa_candidate cluster = { motherId, vector<uint16_t>(), 0.0, 0.0, 0.0, 0.0, 0.0, mother->GetTime() };
        cluster.theta = mother_angles.Theta();
        cluster.phi = mother_angles.Phi();

        if (fRand)
        {
            auto* distribution = fAngularDistributions[(motherId - 1) % fTotalCrystals];
            if (distribution)
            {
                Double_t randTheta = 0., randPhi = 0.;
                distribution->GetRandom2(randPhi, randTheta);
                cluster.theta = TMath::DegToRad() * randTheta;
                cluster.phi = TMath::DegToRad() * randPhi;
            }
        }

        addCrystal2Cluster(cluster, mother);
        isUsed[i] = true;

        for (size_t j = i + 1; j < crystals.size(); j++)
        {
            // The saturated crystals without energy from the ToT have their own cluster
            const auto* hit = crystals[j].hit;
            if (isUsed[j] || (crystals[j].isSaturated && !(hit->GetEnergy() > 0.)))
                continue;

            const auto& angles = R3BCalifaGeometry::Instance()->GetAngles(hit->GetCrystalId());
            if (InsideClusterWindow(mother_angles, angles))
            {
                addCrystal2Cluster(cluster, hit);
                isUsed[j] = true;
                isSaturated = isSaturated || crystals[j].isSaturated;
            }
        }

        // Type of cluster: 0 proton, 1 gamma, 2 saturation
        const uint8_t clusterType = isSaturated ? 2 : (isProton ? 0 : 1);
        AddCluster(cluster.crystalList,
                   cluster.energy,
                   cluster.nf,
                   cluster.ns,
                   cluster.theta,
                   cluster.phi,
                   cluster.time,
                   clusterType);
    }
}

void R3BCalifaCrystalCal2Cluster::Reset()
{
    // Clear the CA structure
    R3BLOG(debug1, "Clearing CalifaClusterData Structure");
    if (fCalifaClusterData)
        fCalifaClusterData->Clear();
}

void R3BCalifaCrystalCal2Cluster::SelectGeometryVersion(Int_t version)
{
    fGeometryVersion = version;
    R3BLOG(info, "to " << fGeometryVersion);
}

R3BCalifaClusterData* R3BCalifaCrystalCal2Cluster::AddCluster(vector<uint16_t> crystalList,
                                                              Double_t ene,
                                                              Double_t Nf,
                                                              Double_t Ns,
                                                              Double_t pAngle,
                                                              Double_t aAngle,
                                                              ULong64_t time,
                                                              uint8_t clusterType)
{
    TClonesArray& clref = *fCalifaClusterData;
    auto size = clref.GetEntriesFast();
    return new (clref[size]) R3BCalifaClusterData(crystalList, ene, Nf, Ns, pAngle, aAngle, time, clusterType);
}

ClassImp(R3BCalifaCrystalCal2Cluster)
