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

#include "R3BMusliHitPar.h"
#include "R3BLogger.h"

#include <FairLogger.h>
#include <FairParamList.h>

// ---- Standard Constructor ---------------------------------------------------
R3BMusliHitPar::R3BMusliHitPar(const char* name, const char* title, const char* context)
    : FairParGenericSet(name, title, context)
{
    fEaveVsBetaHitParams = new TArrayD(fNumTypes);
    fEcorrBetaHitParams = new TArrayD(fNumTypes * fNumParamsEcorrBetaFit);
    fZHitParams = new TArrayD(fNumTypes * fNumParamsZFit);
}

// ----  Destructor ------------------------------------------------------------
R3BMusliHitPar::~R3BMusliHitPar()
{
    delete fEaveVsBetaHitParams;
    delete fEcorrBetaHitParams;
    delete fZHitParams;
}

// ----  Method clear ----------------------------------------------------------
void R3BMusliHitPar::clear()
{
    status = kFALSE;
    resetInputVersions();
}

// ----  Method putParams ------------------------------------------------------
void R3BMusliHitPar::putParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(fatal, "Could not find FairParamList");
        return;
    }

    list->add("musliNumGroupsAnodesPar", fNumGroups);
    list->add("musliNumTypesPar", fNumTypes);
    list->add("musliMaxMultPar", fMaxMult);
    list->add("musliNumParamsEcorrBetaFitPar", fNumParamsEcorrBetaFit);
    list->add("musliNumParamsZFitPar", fNumParamsZFit);

    // The arrays have to be given by reference: FairParamList has no method for a TArrayD*,
    // and the compiler would convert the pointer to Bool_t and store just a "1"
    fEaveVsBetaHitParams->Set(fNumTypes);
    list->add("musliEaveVsBetaHitPar", *fEaveVsBetaHitParams);

    fEcorrBetaHitParams->Set(fNumTypes * fNumParamsEcorrBetaFit);
    list->add("musliEcorrBetaHitPar", *fEcorrBetaHitParams);

    fZHitParams->Set(fNumTypes * fNumParamsZFit);
    list->add("musliZHitPar", *fZHitParams);
}

// ----  Method getParams ------------------------------------------------------
Bool_t R3BMusliHitPar::getParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(fatal, "Could not find FairParamList");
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

    if (!fill("musliNumGroupsAnodesPar", &fNumGroups) || !fill("musliNumTypesPar", &fNumTypes) ||
        !fill("musliMaxMultPar", &fMaxMult) || !fill("musliNumParamsEcorrBetaFitPar", &fNumParamsEcorrBetaFit) ||
        !fill("musliNumParamsZFitPar", &fNumParamsZFit))
    {
        return kFALSE;
    }

    fEaveVsBetaHitParams->Set(fNumTypes);
    if (!fill("musliEaveVsBetaHitPar", fEaveVsBetaHitParams))
    {
        return kFALSE;
    }

    fEcorrBetaHitParams->Set(fNumTypes * fNumParamsEcorrBetaFit);
    if (!fill("musliEcorrBetaHitPar", fEcorrBetaHitParams))
    {
        return kFALSE;
    }

    fZHitParams->Set(fNumTypes * fNumParamsZFit);
    return fill("musliZHitPar", fZHitParams);
}

// ----  Method print ----------------------------------------------------------
void R3BMusliHitPar::print() { printParams(); }

// ----  Method printParams ----------------------------------------------------
void R3BMusliHitPar::printParams()
{
    R3BLOG(info, "Nb of musli groups anodes signals: " << fNumGroups);
    R3BLOG(info, "Nb of musli data types: " << fNumTypes);
    R3BLOG(info, "Nb of parameters in the EcorrBeta Fit: " << fNumParamsEcorrBetaFit);
    R3BLOG(info, "Nb of parameters in the Z vs Sqrt(e) Fit: " << fNumParamsZFit);

    for (Int_t type = 0; type < fNumTypes; type++)
    {
        LOG(info) << "Types of Musli Hit Data : " << type + 1;
        LOG(info) << "fEaveVsBetaHitParams : " << fEaveVsBetaHitParams->GetAt(type);
    }

    const auto printFit = [this](const char* name, const TArrayD& params, Int_t nbParams)
    {
        for (Int_t type = 0; type < fNumTypes; type++)
        {
            LOG(info) << "Types of Musli Hit Data : " << type + 1;
            for (Int_t par = 0; par < nbParams; par++)
            {
                LOG(info) << name << " : FitParam(" << par << ") = " << params.GetAt(type * nbParams + par);
            }
        }
    };
    printFit("fEcorrBetaHitParams", *fEcorrBetaHitParams, fNumParamsEcorrBetaFit);
    printFit("fZHitParams", *fZHitParams, fNumParamsZFit);
}

ClassImp(R3BMusliHitPar)
