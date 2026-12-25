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

// ----------------------------------------------------------------------
// Functions shared by the parameter containers and the pedestal tasks.
// The parameters are stored as: pads in X (Xdown and Xup), and pads in Y
// ----------------------------------------------------------------------

// ------------------------------------------------------------
// -----                 R3BMwpcPedestals                 -----
// -----    Created 25/12/26 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------

#pragma once

#include "R3BLogger.h"
#include "R3BMwpcGeometry.h"

#include <FairLogger.h>
#include <FairParamList.h>

#include <TArrayF.h>
#include <TF1.h>
#include <TH1F.h>
#include <TString.h>

#include <vector>

namespace R3B::Mwpc
{
    // ---- Parameter containers -----------------------------------------------

    inline bool PutCalParams(FairParamList* list,
                             const TString& det,
                             TArrayF& params,
                             Int_t nbPadsX,
                             Int_t nbPadsY,
                             Int_t nbParams)
    {
        if (!list)
        {
            R3BLOG(error, "Could not find FairParamList for " << det);
            return false;
        }

        const auto size = (nbPadsX + nbPadsY) * nbParams;
        LOG(info) << "Array Size: " << size;
        params.Set(size);

        list->add(det + "CalPar", params);
        list->add(det + "PadXNumberPar", nbPadsX);
        list->add(det + "PadYNumberPar", nbPadsY);
        list->add(det + "ParamsFitPar", nbParams);
        return true;
    }

    inline bool GetCalParams(FairParamList* list,
                             const TString& det,
                             TArrayF& params,
                             Int_t& nbPadsX,
                             Int_t& nbPadsY,
                             Int_t& nbParams)
    {
        if (!list)
        {
            R3BLOG(error, "Could not find FairParamList for " << det);
            return false;
        }

        const auto fill = [&](const char* name, auto* value)
        {
            const bool found = list->fill(det + name, value);
            R3BLOG_IF(error, !found, "Could not initialize " << det << name);
            return found;
        };

        if (!fill("PadXNumberPar", &nbPadsX) || !fill("PadYNumberPar", &nbPadsY) || !fill("ParamsFitPar", &nbParams))
        {
            return false;
        }

        const auto size = (nbPadsX + nbPadsY) * nbParams;
        LOG(info) << "Array Size: " << size;
        params.Set(size);
        return fill("CalPar", &params);
    }

    // Position of a pad (0-based) in the array of pads, or -1 if the plane does not exist
    inline int GetPadIndex(int plane, int pad, int nbPadsX, bool hasTwoPlanesInX)
    {
        switch (plane)
        {
            case PlaneX:
                return pad;
            case PlaneXup:
                return hasTwoPlanesInX ? pad + nbPadsX / 2 : -1;
            case PlaneY:
                return pad + nbPadsX;
            default:
                return -1;
        }
    }

    // Plane and pad (1-based) of a position in the array of pads
    inline TString GetPadName(int index, int nbPadsX, bool hasTwoPlanesInX)
    {
        if (index >= nbPadsX)
        {
            return TString::Format("plane %d and pad %d", PlaneY, index + 1 - nbPadsX);
        }
        if (hasTwoPlanesInX && index >= nbPadsX / 2)
        {
            return TString::Format("plane %d and pad %d", PlaneXup, index + 1 - nbPadsX / 2);
        }
        return TString::Format("plane %d and pad %d", PlaneX, index + 1);
    }

    inline void PrintCalParams(const TArrayF& params,
                               Int_t nbPadsX,
                               Int_t nbPadsY,
                               Int_t nbParams,
                               bool hasTwoPlanesInX)
    {
        for (Int_t i = 0; i < nbPadsX + nbPadsY; i++)
        {
            LOG(info) << "Parameters for " << GetPadName(i, nbPadsX, hasTwoPlanesInX);
            for (Int_t j = 0; j < nbParams; j++)
            {
                LOG(info) << "FitParam(" << j << ") = " << params.GetAt(i * nbParams + j);
            }
        }
    }

    // ---- Search of pedestals ------------------------------------------------

    struct PedestalSettings
    {
        Int_t nbPadsX;
        Int_t nbPadsY;
        Int_t nbParams;
        Int_t left;
        Int_t right;
        Int_t minStatistics;
    };

    // Fits the charge of each pad to a Gaussian function to get its pedestal: mean and sigma.
    // The pads without enough statistics are considered as dead pads: -1 and 0
    template <typename CalPar>
    void SearchPedestals(CalPar& calPar,
                         const std::vector<TH1F*>& hists,
                         const PedestalSettings& settings,
                         bool hasTwoPlanesInX)
    {
        calPar.SetNumPadsX(settings.nbPadsX);
        calPar.SetNumPadsY(settings.nbPadsY);
        calPar.SetNumParametersFit(settings.nbParams);
        calPar.GetPadCalParams()->Set(settings.nbParams * (settings.nbPadsX + settings.nbPadsY));

        for (Int_t i = 0; i < static_cast<Int_t>(hists.size()); i++)
        {
            Double_t mean = -1.;
            Double_t sigma = 0.;
            if (hists[i]->GetEntries() > settings.minStatistics)
            {
                // Fit around the charge with the maximum number of counts
                const auto maxcharge = hists[i]->GetXaxis()->GetBinCenter(hists[i]->GetMaximumBin());
                TF1 fit("f1", "gaus", settings.left, settings.right);
                hists[i]->Fit(&fit, "QON", "", maxcharge - 80., maxcharge + 80.);
                mean = fit.GetParameter(1);
                sigma = fit.GetParameter(2);
            }
            else
            {
                R3BLOG(warn, "Histogram not fitted in " << GetPadName(i, settings.nbPadsX, hasTwoPlanesInX));
            }
            calPar.SetPadCalParams(static_cast<Float_t>(mean), i * settings.nbParams);
            calPar.SetPadCalParams(static_cast<Float_t>(sigma), i * settings.nbParams + 1);
        }
        calPar.setChanged();
    }
} // namespace R3B::Mwpc
