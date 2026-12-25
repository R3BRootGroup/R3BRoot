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
// Functions shared by the online tasks of the MWPCs
// ----------------------------------------------------------------------

#pragma once

#include "R3BMwpcCalData.h"
#include "R3BMwpcGeometry.h"

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TH1.h>
#include <TString.h>

namespace R3B::Mwpc
{
    // The canvas is divided in nx * ny pads, or not divided by default
    inline TCanvas* CreateCanvas(const TString& name, const TString& title, int nx = 0, int ny = 0)
    {
        auto* canvas = new TCanvas(name, title, 10, 10, 800, 700); // NOLINT, owned by ROOT
        if (nx > 0 && ny > 0)
        {
            canvas->Divide(nx, ny);
        }
        return canvas;
    }

    // Draws the histogram in a pad of the canvas (0 for the canvases that are not divided)
    inline void DrawHist(TCanvas* canvas, int pad, TH1* hist)
    {
        canvas->cd(pad);
        hist->Draw(hist->GetDimension() == 2 ? "col" : "");
    }

    // Sets the common style of the histograms
    inline void SetStyle(TH1* hist, const TString& xTitle, const TString& yTitle, double yOffset = 1.1)
    {
        hist->GetXaxis()->SetTitle(xTitle);
        hist->GetYaxis()->SetTitle(yTitle);
        hist->GetYaxis()->SetTitleOffset(static_cast<Float_t>(yOffset));
        for (auto* axis : { hist->GetXaxis(), hist->GetYaxis() })
        {
            axis->CenterTitle(true);
            axis->SetLabelSize(0.045);
            axis->SetTitleSize(0.045);
        }
    }

    inline bool HasData(const TClonesArray* items) { return items && items->GetEntriesFast() > 0; }

    inline void ClearData(TClonesArray* items)
    {
        if (items)
        {
            items->Clear();
        }
    }

    // Pads (1-based) with the maximum charge in X and Y, or -1 if there are no charges
    class MaxPads
    {
      public:
        void Add(const R3BMwpcCalData& hit)
        {
            if (hit.GetPlane() == PlaneX || hit.GetPlane() == PlaneXup)
            {
                fX.Add(hit);
            }
            else if (hit.GetPlane() == PlaneY)
            {
                fY.Add(hit);
            }
        }

        [[nodiscard]] int GetX() const { return fX.pad; }
        [[nodiscard]] int GetY() const { return fY.pad; }

      private:
        struct Max
        {
            int pad = -1;
            int charge = 0; // truncated to an integer

            void Add(const R3BMwpcCalData& hit)
            {
                if (hit.GetQ() > charge)
                {
                    pad = static_cast<int>(hit.GetPad());
                    charge = static_cast<int>(hit.GetQ());
                }
            }
        };

        Max fX;
        Max fY;
    };
} // namespace R3B::Mwpc
