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
// -----         R3BAmsStripCal2Hit source file                        -----
// -----             Created 01/06/18  by J.L. Rodriguez-Sanchez       -----
// -------------------------------------------------------------------------

// AMS headers
#include "R3BAmsStripCal2Hit.h"
#include "R3BAmsHitData.h"
#include "R3BAmsLayout.h"
#include "R3BAmsMappingPar.h"
#include "R3BAmsStripCalData.h"
#include "R3BLogger.h"

// Fair headers
#include <FairRootManager.h>
#include <FairRuntimeDb.h>

// ROOT headers
#include <TMath.h>
#include <TSpectrum.h>
#include <TVector3.h>

#include <algorithm>
#include <cmath>

using namespace R3B::Ams;

namespace
{
    // Position in the laboratory for the experiments with one detector at each side of the beam.
    // The S-side goes along the beam
    enum class Side
    {
        top,
        right,
        bottom,
        left
    };

    TVector3 GetBoxPosition(Side side, Double_t distance, Double_t posS, Double_t posK)
    {
        constexpr Double_t distToBeam = CenterK + 1.;
        const auto z = distance + posS; // FIXME:Fix offsets for s444_2019 and s515_2021
        switch (side)
        {
            case Side::top:
                return { CenterK - posK, distToBeam, z };
            case Side::right:
                return { -distToBeam, CenterK - posK, z };
            case Side::bottom:
                return { posK - CenterK, -distToBeam, z };
            case Side::left:
                return { distToBeam, posK - CenterK, z };
        }
        return {};
    }

    // Position in the laboratory of a hit. The detector is 0-based, posS and posK are the positions in the detector
    TVector3 GetLabPosition(const R3BAmsMappingPar& map, Int_t det, Double_t posS, Double_t posK)
    {
        const Double_t distance = map.GetDist2target(det + 1);
        const auto relS = posS - CenterS;
        const auto relK = posK - CenterK;

        switch (map.GetGeometry())
        {
            case 2019: // s444
            {
                constexpr Side sides[] = { Side::top, Side::right, Side::bottom, Side::left };
                if (det < 4)
                {
                    return GetBoxPosition(sides[det], distance, posS, posK);
                }
                break;
            }
            case 2021: // s515
            {
                constexpr Side sides[] = { Side::left, Side::top, Side::bottom, Side::right };
                if (det < 4)
                {
                    return GetBoxPosition(sides[det], distance, posS, posK);
                }
                break;
            }
            case 2020: // s455(2021) and eng.-run 2019
            {
                const auto theta = map.GetAngleTheta(det + 1) * TMath::DegToRad();
                const auto sign = (det == 0 || det == 1 || det == 4) ? 1. : -1.;
                return { distance * std::sin(theta) - sign * relS * std::cos(theta),
                         sign * relK + map.GetOffsetY(det + 1),
                         distance * std::cos(theta) + sign * relS * std::sin(theta) };
            }
            case 202011: // Cosmic test with 6 AMS detectors
            {
                const auto signS = (det == 1 || det == 2 || det == 3) ? -1. : 1.;
                const auto signK = (det == 0 || det == 3 || det == 4) ? 1. : -1.;
                return { signS * relS, signK * relK, distance };
            }
            default:
                break;
        }
        R3BLOG(warn, "Position not defined for the detector " << det + 1 << " and geometry " << map.GetGeometry());
        return {};
    }
} // namespace

// R3BAmsStripCal2Hit: Default Constructor --------------------------
R3BAmsStripCal2Hit::R3BAmsStripCal2Hit()
    : R3BAmsStripCal2Hit("R3B Hit-AMS Calibrator", 1)
{
}

// R3BAmsStripCal2Hit: Standard Constructor --------------------------
R3BAmsStripCal2Hit::R3BAmsStripCal2Hit(const TString& name, Int_t iVerbose)
    : FairTask(name, iVerbose)
{
}

// Virtual R3BAmsStripCal2Hit: Destructor
R3BAmsStripCal2Hit::~R3BAmsStripCal2Hit() = default;

void R3BAmsStripCal2Hit::SetParContainers()
{
    // Parameter Container
    // Reading amsMappingPar from FairRuntimeDb
    auto* rtdb = FairRuntimeDb::instance();
    R3BLOG_IF(fatal, !rtdb, "FairRuntimeDb not found");

    fMap_Par = dynamic_cast<R3BAmsMappingPar*>(rtdb->getContainer("amsMappingPar"));
    if (!fMap_Par)
    {
        R3BLOG(error, "Couldn't get handle on amsMappingPar container");
    }
    else
    {
        R3BLOG(info, "amsMappingPar container open");
    }
}

void R3BAmsStripCal2Hit::SetParameter()
{
    //--- Parameter Container ---
    fMaxNumDet = fMap_Par->GetNumDets(); // Number of ams detectors
    R3BLOG(info, "Nb of detectors from mapping " << fMaxNumDet);
    fMap_Par->printParams();

    for (auto i = static_cast<Int_t>(fHams.size()); i < fMaxNumDet * NbSides; i++)
    {
        auto hist = std::make_unique<TH1F>(TString::Format("hams_%d", i + 1), "", NbStrips, -0.5, NbStrips - 0.5);
        hist->SetDirectory(nullptr);
        fHams.push_back(std::move(hist));
    }
}

// -----   Public method Init   --------------------------------------------
InitStatus R3BAmsStripCal2Hit::Init()
{
    R3BLOG(info, "");

    // INPUT DATA
    auto* rootManager = FairRootManager::Instance();
    if (!rootManager)
    {
        R3BLOG(error, "FairRootManager not found");
        return kFATAL;
    }

    fAmsStripCalDataCA = dynamic_cast<TClonesArray*>(rootManager->GetObject("AmsStripCalData"));
    if (!fAmsStripCalDataCA)
    {
        R3BLOG(error, "AmsStripCalData not found");
        return kFATAL;
    }

    if (!fMap_Par)
    {
        R3BLOG(error, "amsMappingPar container not found");
        return kFATAL;
    }

    // Set container with mapping parameters
    SetParameter();
    fSpectrum = std::make_unique<TSpectrum>(10000);

    // OUTPUT DATA
    // Hit data
    fAmsHitDataCA = std::make_unique<TClonesArray>("R3BAmsHitData");
    rootManager->Register("AmsHitData", "AMS Hit", fAmsHitDataCA.get(), !fOnline);

    return kSUCCESS;
}

// -----   Public method ReInit   ----------------------------------------------
InitStatus R3BAmsStripCal2Hit::ReInit()
{
    SetParContainers();
    SetParameter();
    return kSUCCESS;
}

// -----   Public method Execution   --------------------------------------------
void R3BAmsStripCal2Hit::Exec(Option_t* /*option*/)
{
    // Reset entries in output arrays, local arrays
    Reset();

    // Reading the Input -- Cal Data --
    const auto nHits = fAmsStripCalDataCA->GetEntriesFast();
    if (nHits == 0)
    {
        return;
    }

    for (Int_t i = 0; i < nHits; i++)
    {
        const auto* calData = dynamic_cast<const R3BAmsStripCalData*>(fAmsStripCalDataCA->At(i));
        if (!calData)
        {
            continue;
        }

        const auto detId = calData->GetDetId();
        const auto sideId = calData->GetSideId();
        if (!IsInRange(detId, fMaxNumDet) || !IsInRange(sideId, NbSides))
        {
            R3BLOG(warn, "Side " << sideId << " of the detector " << detId << " is not in the parameters");
            continue;
        }
        fHams[detId * NbSides + sideId]->SetBinContent(calData->GetStripId() + 1, calData->GetEnergy());
    }

    for (Int_t i = 0; i < fMaxNumDet; i++)
    {
        const auto clustersS = FindClusters(*fHams[i * NbSides + SideS], PitchS);
        const auto clustersK = FindClusters(*fHams[i * NbSides + SideK], PitchK);
        const auto mulS = static_cast<Int_t>(clustersS.size());
        const auto mulK = static_cast<Int_t>(clustersK.size());

        // Add hits per detector from the maximum energy to the lower one, but limiting the number
        // of clusters per detector to fMaxNumClusters
        for (Int_t mul = 0; mul < std::min({ mulS, mulK, fMaxNumClusters }); mul++)
        {
            const auto master = GetLabPosition(*fMap_Par, i, clustersS[mul].position, clustersK[mul].position);
            AddHitData(i, mul, clustersS[mul], clustersK[mul], master, mulS, mulK);
        }
    }

    for (auto& hist : fHams)
    {
        hist->Reset();
    }
}

// -----   Private method to define clusters   --------------------------------
std::vector<R3BAmsStripCal2Hit::Cluster> R3BAmsStripCal2Hit::FindClusters(TH1F& hist, Double_t pitch)
{
    constexpr Int_t MaxStripsLeft = 10;

    std::vector<Cluster> clusters;
    const auto nbPeaks = fSpectrum->Search(&hist, 1., "goff", 0.0001);
    for (Int_t i = 0; i < nbPeaks; i++)
    {
        const auto peak = static_cast<Int_t>(fSpectrum->GetPositionX()[i]);

        // The bin of a strip is strip + 1
        Int_t initstrip = peak;
        while (peak - initstrip < MaxStripsLeft && hist.GetBinContent(initstrip) > 0)
        {
            initstrip--;
        }
        initstrip = std::max(initstrip, 0);

        // First strip without energy on the right of the peak
        Int_t finalstrip = peak + 1;
        while (finalstrip < hist.GetNbinsX() && hist.GetBinContent(finalstrip + 1) > 0)
        {
            finalstrip++;
        }

        Double_t sumEnergy = 0.;
        Double_t sumPosition = 0.;
        for (Int_t strip = initstrip; strip < finalstrip; strip++)
        {
            const auto energy = hist.GetBinContent(strip + 1);
            sumPosition += energy * strip;
            sumEnergy += energy;
            hist.SetBinContent(strip + 1, 0.);
        }

        if (sumEnergy > fThSum)
        {
            clusters.push_back({ sumEnergy, sumPosition / sumEnergy * pitch / 1000. });
        }
    }
    return clusters;
}

// -----   Public method Reset   ------------------------------------------------
void R3BAmsStripCal2Hit::Reset()
{
    R3BLOG(debug1, "Clearing HitData Structure");
    if (fAmsHitDataCA)
    {
        fAmsHitDataCA->Clear();
    }
}

// -----   Private method AddHitData  --------------------------------------------
R3BAmsHitData* R3BAmsStripCal2Hit::AddHitData(Int_t detid,
                                              Int_t numhit,
                                              const Cluster& clusterS,
                                              const Cluster& clusterK,
                                              const TVector3& master,
                                              Int_t mulS,
                                              Int_t mulK)
{
    // It fills the R3BAmsHitData
    auto& clref = *fAmsHitDataCA;
    return new (clref[clref.GetEntriesFast()]) R3BAmsHitData(
        detid, numhit, clusterS.position, clusterK.position, master, clusterS.energy, clusterK.energy, mulS, mulK);
}

ClassImp(R3BAmsStripCal2Hit)
