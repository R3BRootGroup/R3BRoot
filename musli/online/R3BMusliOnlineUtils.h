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
// Functions shared by the online tasks of MUSLI
// ----------------------------------------------------------------------

#pragma once

#include "R3BLogger.h"
#include "R3BMusliCalData.h"
#include "R3BMusliHitData.h"
#include "R3BMusliLayout.h"
#include "R3BMusliMappedData.h"

#include <TCanvas.h>
#include <TClonesArray.h>
#include <TH1.h>
#include <TString.h>

#include <array>
#include <limits>

namespace R3B::Musli
{
    // ---- Names, canvases and style of the histograms ------------------------

    // Anodes of a group, to be used in the names: "a1_a2", "a1_to_a4", ...
    inline TString NameOfAnodes(const AnodeType& type, int group)
    {
        const int first = group * type.nbAnodes + 1;
        const int last = first + type.nbAnodes - 1;
        return TString::Format("a%d", first) + (type.nbAnodes == 2 ? "_" : "_to_") + TString::Format("a%d", last);
    }

    // Anodes of a group, to be used in the titles: "A01 and A02", "A01 to A04", ...
    inline TString TitleOfAnodes(const AnodeType& type, int group)
    {
        const int first = group * type.nbAnodes + 1;
        const int last = first + type.nbAnodes - 1;
        return TString::Format("A%02d", first) + (type.nbAnodes == 2 ? " and " : " to ") +
               TString::Format("A%02d", last);
    }

    // The canvas is divided in nx * ny pads, or not divided by default
    inline TCanvas* CreateCanvas(const TString& name, int nx = 0, int ny = 0)
    {
        auto* canvas = new TCanvas(name, "", 10, 10, 800, 700); // NOLINT, owned by ROOT
        if (nx > 0 && ny > 0)
        {
            canvas->Divide(nx, ny);
        }
        return canvas;
    }

    // Sets the common style and draws the histogram in a pad (0 for the canvases that are not divided)
    inline void DrawHist(TCanvas* canvas, int pad, TH1* hist, const char* xTitle, const char* yTitle)
    {
        hist->GetXaxis()->SetTitle(xTitle);
        hist->GetYaxis()->SetTitle(yTitle);
        hist->GetYaxis()->SetTitleOffset(1.1);
        for (auto* axis : { hist->GetXaxis(), hist->GetYaxis() })
        {
            axis->CenterTitle(true);
            axis->SetLabelSize(0.045);
            axis->SetTitleSize(0.045);
        }
        hist->SetFillColor(31);
        canvas->cd(pad);
        hist->Draw(hist->GetDimension() == 2 ? "COL" : "");
    }

    // ---- Data of one event --------------------------------------------------

    // Value of the quantities that have not been measured
    inline constexpr double NaN = std::numeric_limits<double>::quiet_NaN();

    struct MappedSignal
    {
        int mult = 0;
        UInt_t energy = 0; // first hit
        UInt_t time = 0;   // first hit
    };

    struct CalSignal
    {
        int mult = 0;
        double energy = NaN; // first hit
        double dt = NaN;     // first hit
    };

    struct HitType
    {
        int mult = 0;
        double energy = NaN; // first hit
        double charge = NaN; // first hit
        double xpos = NaN;   // first hit
        double theta = NaN;  // first hit
    };

    // Calls store(element, item) for the first item of each signal or type, and counts all of them.
    // getId gives the signal or type of the item (1-based)
    template <typename Item, typename Array, typename GetId, typename Store>
    void ReadItems(const TClonesArray& items, Array& elements, GetId getId, Store store)
    {
        for (int i = 0; i < items.GetEntriesFast(); i++)
        {
            const auto* item = dynamic_cast<const Item*>(items.At(i));
            if (!item)
            {
                continue;
            }
            const auto index = static_cast<int>(getId(*item)) - 1;
            if (index < 0 || index >= static_cast<int>(elements.size()))
            {
                R3BLOG(warn, item->ClassName() << " with a wrong signal or type: " << index + 1);
                continue;
            }
            if (elements[index].mult == 0)
            {
                store(elements[index], *item);
            }
            elements[index].mult++;
        }
    }

    inline auto ReadMappedData(const TClonesArray& items)
    {
        std::array<MappedSignal, NbSignals> signals;
        ReadItems<R3BMusliMappedData>(
            items,
            signals,
            [](const auto& item) { return item.GetSignal(); },
            [](auto& signal, const auto& item)
            {
                signal.energy = item.GetEnergy();
                signal.time = item.GetTime();
            });
        return signals;
    }

    inline auto ReadCalData(const TClonesArray& items)
    {
        std::array<CalSignal, NbGroups> signals;
        ReadItems<R3BMusliCalData>(
            items,
            signals,
            [](const auto& item) { return item.GetSignal(); },
            [](auto& signal, const auto& item)
            {
                signal.energy = item.GetEnergy();
                signal.dt = item.GetDT();
            });
        return signals;
    }

    inline auto ReadHitData(const TClonesArray& items)
    {
        std::array<HitType, NbTypes> types;
        ReadItems<R3BMusliHitData>(
            items,
            types,
            [](const auto& item) { return item.GetType(); },
            [](auto& type, const auto& item)
            {
                type.energy = item.GetEave();
                type.charge = item.GetZcharge();
                type.xpos = item.GetX();
                type.theta = item.GetTheta();
            });
        return types;
    }

    inline bool HasData(const TClonesArray* items) { return items && items->GetEntriesFast() > 0; }
} // namespace R3B::Musli
