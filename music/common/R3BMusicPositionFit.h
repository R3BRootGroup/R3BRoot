/******************************************************************************
 *   Copyright (C) 2026 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2026 Members of R3B Collaboration                          *
 *                                                                            *
 *             This software is distributed under the terms of the            *
 *                 GNU General Public Licence (GPL) version 3,                *
 *                    copied verbatim in the file "LICENSE".                  *
 *                                                                            *
 * In applying this license GSI does not waive the privileges and immunities  *
 * granted to it by virtue of its status as an Intergovernmental Organization *
 * or submit itself to any jurisdiction.                                      *
 ******************************************************************************/

// ------------------------------------------------------------
// -----                R3BMusicPositionFit               -----
// -----    Created 25/12/26 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------

// ----------------------------------------------------------------------
// Functions shared by the tasks that search the parameters for the position
// calibration, from the tracks measured with two detectors: A and B
// ----------------------------------------------------------------------

#pragma once

#include "R3BMusicCalPar.h"
#include "R3BMusicMappedEvent.h"

#include <TF1.h>
#include <TGraph.h>
#include <TString.h>

#include <memory>
#include <vector>

namespace R3B::Music
{
    // Position as a function of the drift time, one graph per anode
    using PositionGraphs = std::vector<std::unique_ptr<TGraph>>;

    inline PositionGraphs CreatePositionGraphs(int nbAnodes)
    {
        PositionGraphs graphs;
        for (int i = 0; i < nbAnodes; i++)
        {
            const auto name = TString::Format("fg1_Anode_%d", i + 1);
            auto graph = std::make_unique<TGraph>();
            graph->SetName(name);
            graph->SetTitle(name);
            graph->SetFillColor(1);
            graph->SetLineColor(0);
            graph->SetMarkerColor(4);
            graph->SetMarkerStyle(20);
            graph->SetMarkerSize(1.2);
            graphs.push_back(std::move(graph));
        }
        return graphs;
    }

    // Track in the plane XZ, from the positions measured in the detectors A and B: x = offset + slope * z
    struct Track
    {
        Track(Double_t xA, Double_t xB, Float_t zA, Float_t zB)
            : slope((xB - xA) / (zB - zA))
            , offset(xA - slope * zA)
        {
        }

        [[nodiscard]] Double_t GetX(Double_t z) const { return offset + slope * z; }

        Double_t slope;
        Double_t offset;
    };

    // Adds the hits of one event. getDriftTime gives the drift time from the difference (time - Tref)
    template <typename GetDriftTime>
    void FillPositionGraphs(const PositionGraphs& graphs,
                            const MappedEvent& event,
                            const Track& track,
                            Float_t posMusic,
                            GetDriftTime getDriftTime)
    {
        for (int i = 0; i < static_cast<int>(graphs.size()); i++)
        {
            for (const auto& hit : event.GetHits(i))
            {
                if (hit.energy > 0.)
                {
                    // Anode is 50mm, first anode is at 175mm with respect to the center of music detector
                    graphs[i]->SetPoint(graphs[i]->GetN(),
                                        getDriftTime(hit.time - event.GetTref()),
                                        track.GetX(posMusic - 175.0 + i * 50.0));
                }
            }
        }
    }

    struct PositionFitSettings
    {
        Int_t nbParams;    // for the energy
        Int_t nbPosParams; // for the position
        Int_t minStatistics;
        Int_t left;
        Int_t right;
    };

    // Fits the graphs to get the parameters, and writes them in the output file.
    // The anodes without enough statistics are considered as dead anodes
    inline void FitPositionGraphs(R3BMusicCalPar& calPar,
                                  const PositionGraphs& graphs,
                                  const PositionFitSettings& settings)
    {
        const auto nbAnodes = static_cast<Int_t>(graphs.size());
        calPar.SetNumAnodes(nbAnodes);
        calPar.SetNumParamsEFit(settings.nbParams);
        calPar.SetNumParamsPosFit(settings.nbPosParams);
        calPar.GetAnodeCalParams()->Set(settings.nbParams * nbAnodes);
        calPar.GetPosParams()->Set(settings.nbPosParams * nbAnodes);

        TF1 fit("fit", "pol1", settings.left, settings.right);
        fit.SetLineColor(2);
        for (Int_t i = 0; i < nbAnodes; i++)
        {
            if (graphs[i]->GetN() > settings.minStatistics)
            {
                calPar.SetInUse(1, i + 1);
                graphs[i]->Fit(&fit, "QR0");
                calPar.SetPosParams(static_cast<Float_t>(fit.GetParameter(0)), i * settings.nbPosParams);
                calPar.SetPosParams(static_cast<Float_t>(fit.GetParameter(1)), i * settings.nbPosParams + 1);
            }
            else
            {
                calPar.SetAnodeCalParams(-1.0, i * settings.nbParams + 1);
            }
            graphs[i]->Write();
        }
        calPar.setChanged();
    }
} // namespace R3B::Music
