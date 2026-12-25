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

// ------------------------------------------------------------------
// -----            R3BMusicHitPar source file                  -----
// -----       Created 24/11/19  by J.L. Rodriguez-Sanchez      -----
// ------------------------------------------------------------------

#include "R3BMusicHitPar.h"
#include "R3BLogger.h"

#include <FairLogger.h>
#include <FairParamList.h>

namespace
{
    constexpr Int_t NbAngCorParams = 3;
} // namespace

// ---- Standard Constructor ---------------------------------------------------
R3BMusicHitPar::R3BMusicHitPar(const char* name, const char* title, const char* context)
    : FairParGenericSet(name, title, context)
{
    fDetZHitParams = new TArrayF(fNumParamsZFit); // 2 Parameters for Z (Linear fits)
    fIn_use = new TArrayI(fNumAnodes);
    fAnode_pos = new TArrayF(fNumAnodes);
    fAngCorParams = new TArrayF(NbAngCorParams);
}

// ----  Destructor ------------------------------------------------------------
R3BMusicHitPar::~R3BMusicHitPar()
{
    delete fDetZHitParams;
    delete fIn_use;
    delete fAnode_pos;
    delete fAngCorParams;
}

// ----  Method clear ----------------------------------------------------------
void R3BMusicHitPar::clear()
{
    status = kFALSE;
    resetInputVersions();
}

// ----  Method putParams ------------------------------------------------------
void R3BMusicHitPar::putParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(error, "Could not find FairParamList");
        return;
    }

    R3BLOG(info, "Nb of anodes: " << fNumAnodes);
    list->add("musicAnodeNumberPar", fNumAnodes);

    fAngCorParams->Set(NbAngCorParams);
    list->add("musicAngCorHitPar", *fAngCorParams);

    fIn_use->Set(fNumAnodes);
    list->add("musicInUsePar", *fIn_use);

    fAnode_pos->Set(fNumAnodes);
    list->add("musicAnodePosPar", *fAnode_pos);

    R3BLOG(info, "Nb of parameters for charge-Z: " << fNumParamsZFit);
    list->add("musicZHitParamsFitPar", fNumParamsZFit);
    fDetZHitParams->Set(fNumParamsZFit);
    list->add("musicZHitPar", *fDetZHitParams);
}

// ----  Method getParams ------------------------------------------------------
Bool_t R3BMusicHitPar::getParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(error, "Could not find FairParamList");
        return kFALSE;
    }

    const auto fill = [list](const char* name, auto* value)
    {
        const bool found = list->fill(name, value);
        if (!found)
        {
            LOG(error) << "Could not initialize " << name;
        }
        return found;
    };

    if (!fill("musicAnodeNumberPar", &fNumAnodes))
    {
        return kFALSE;
    }
    R3BLOG(info, "Nb of anodes: " << fNumAnodes);

    // The angular correction is optional
    fAngCorParams->Set(NbAngCorParams);
    if (!list->fill("musicAngCorHitPar", fAngCorParams))
    {
        LOG(warn) << "Could not initialize musicAngCorHitPar";
    }

    fIn_use->Set(fNumAnodes);
    if (!fill("musicInUsePar", fIn_use))
    {
        return kFALSE;
    }

    fAnode_pos->Set(fNumAnodes);
    if (!fill("musicAnodePosPar", fAnode_pos) || !fill("musicZHitParamsFitPar", &fNumParamsZFit))
    {
        return kFALSE;
    }

    R3BLOG(info, "Nb of parameters for charge-Z: " << fNumParamsZFit);
    fDetZHitParams->Set(fNumParamsZFit);
    return fill("musicZHitPar", fDetZHitParams);
}

// ----  Method printParams ----------------------------------------------------
void R3BMusicHitPar::printParams()
{
    R3BLOG(info, "Music detector Parameters");
    R3BLOG(info, "Music anodes in use: ");
    for (Int_t j = 0; j < fNumAnodes; j++)
    {
        LOG(info) << "Anode " << j + 1 << " in use " << fIn_use->GetAt(j) << ", Position-Z: " << fAnode_pos->GetAt(j);
    }

    LOG(info) << "FitParam for charge-Z: " << fNumParamsZFit;
    for (Int_t j = 0; j < fNumParamsZFit; j++)
    {
        LOG(info) << "FitParam (" << j + 1 << ") = " << fDetZHitParams->GetAt(j);
    }
}

ClassImp(R3BMusicHitPar)
