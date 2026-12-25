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
// -----             R3BMusicCalPar source file                 -----
// -----         Created 24/11/19  by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------------

#include "R3BMusicCalPar.h"
#include "R3BLogger.h"

#include <FairLogger.h>
#include <FairParamList.h>

// ---- Standard Constructor ---------------------------------------------------
R3BMusicCalPar::R3BMusicCalPar(const char* name, const char* title, const char* context)
    : FairParGenericSet(name, title, context)
{
    fAnodeCalParams = new TArrayF(fNumAnodes * fNumParamsEFit); // 8 anodes * 3 Calibration-Parameters
    fPosParams = new TArrayF(fNumAnodes * fNumParamsPosFit);
    fIn_use = new TArrayI(fNumAnodes);
}

// ----  Destructor ------------------------------------------------------------
R3BMusicCalPar::~R3BMusicCalPar()
{
    delete fAnodeCalParams;
    delete fPosParams;
    delete fIn_use;
}

// ----  Method clear ----------------------------------------------------------
void R3BMusicCalPar::clear()
{
    status = kFALSE;
    resetInputVersions();
}

// ----  Method putParams ------------------------------------------------------
void R3BMusicCalPar::putParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(error, "Could not find FairParamList");
        return;
    }

    list->add("musicAnodeNumberPar", fNumAnodes);
    list->add("musicAnodeEFitPar", fNumParamsEFit);

    fIn_use->Set(fNumAnodes);
    list->add("musicInUsePar", *fIn_use);

    const auto sizeE = fNumAnodes * fNumParamsEFit;
    R3BLOG(info, "Array size for the energy: " << sizeE);
    fAnodeCalParams->Set(sizeE);
    list->add("musicCalEPar", *fAnodeCalParams);

    list->add("musicPosFitPar", fNumParamsPosFit);
    const auto sizePos = fNumAnodes * fNumParamsPosFit;
    R3BLOG(info, "Array size for the position: " << sizePos);
    fPosParams->Set(sizePos);
    list->add("musicPosPar", *fPosParams);
}

// ----  Method getParams ------------------------------------------------------
Bool_t R3BMusicCalPar::getParams(FairParamList* list)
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

    if (!fill("musicAnodeNumberPar", &fNumAnodes) || !fill("musicAnodeEFitPar", &fNumParamsEFit))
    {
        return kFALSE;
    }

    R3BLOG(info, "Nb of anodes: " << fNumAnodes);
    fIn_use->Set(fNumAnodes);
    if (!fill("musicInUsePar", fIn_use))
    {
        return kFALSE;
    }

    const auto sizeE = fNumAnodes * fNumParamsEFit;
    R3BLOG(info, "Parameters for E calibration: " << sizeE);
    fAnodeCalParams->Set(sizeE);
    if (!fill("musicCalEPar", fAnodeCalParams) || !fill("musicPosFitPar", &fNumParamsPosFit))
    {
        return kFALSE;
    }

    const auto sizePos = fNumAnodes * fNumParamsPosFit;
    R3BLOG(info, "Parameters for Position calibration: " << sizePos);
    fPosParams->Set(sizePos);
    return fill("musicPosPar", fPosParams);
}

// ----  Method printParams ----------------------------------------------------
void R3BMusicCalPar::printParams()
{
    R3BLOG(info, "Music anode parameters for energy: " << fNumAnodes * fNumParamsEFit);
    for (Int_t i = 0; i < fNumAnodes; i++)
    {
        LOG(info) << "Anode number: " << i << " in use " << fIn_use->GetAt(i);
        for (Int_t j = 0; j < fNumParamsEFit; j++)
        {
            LOG(info) << "FitParam(" << j << ") = " << fAnodeCalParams->GetAt(i * fNumParamsEFit + j);
        }
    }

    R3BLOG(info, "Music anode parameters for position: " << fNumAnodes * fNumParamsPosFit);
    for (Int_t i = 0; i < fNumAnodes; i++)
    {
        LOG(info) << "Anode number: " << i;
        for (Int_t j = 0; j < fNumParamsPosFit; j++)
        {
            LOG(info) << "FitParam(" << j << ") = " << fPosParams->GetAt(i * fNumParamsPosFit + j);
        }
    }
}

ClassImp(R3BMusicCalPar)
