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

#include "R3BMusliCalPar.h"
#include "R3BLogger.h"

#include <FairLogger.h>
#include <FairParamList.h>

namespace
{
    // Prints the parameters of all the groups of anodes
    void PrintFitParams(const TArrayF& params, Int_t nbGroups, Int_t nbParams)
    {
        for (Int_t group = 0; group < nbGroups; group++)
        {
            LOG(info) << "Group of Anodes number: " << group + 1;
            for (Int_t par = 0; par < nbParams; par++)
            {
                LOG(info) << "FitParam(" << par << ") = " << params.GetAt(group * nbParams + par);
            }
        }
    }
} // namespace

// ---- Standard Constructor ---------------------------------------------------
R3BMusliCalPar::R3BMusliCalPar(const char* name, const char* title, const char* context)
    : FairParGenericSet(name, title, context)
{
    fIn_use = new TArrayI(fNumSignals);
    fEneCalParams = new TArrayF(fNumGroupsAnodes * fNumParamsEneFit);
    fPosCalParams = new TArrayF(fNumGroupsAnodes * fNumParamsPosFit);
    fMultHitCalParams = new TArrayF(fNumGroupsAnodes * fNumParamsMultHit);
}

// ----  Destructor ------------------------------------------------------------
R3BMusliCalPar::~R3BMusliCalPar()
{
    delete fIn_use;
    delete fEneCalParams;
    delete fPosCalParams;
    delete fMultHitCalParams;
}

// ----  Method clear ----------------------------------------------------------
void R3BMusliCalPar::clear()
{
    status = kFALSE;
    resetInputVersions();
}

// ----  Method putParams ------------------------------------------------------
void R3BMusliCalPar::putParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(fatal, "Could not find FairParamList");
        return;
    }

    list->add("musliNumSignalsPar", fNumSignals);
    list->add("musliNumGroupsAnodesPar", fNumGroupsAnodes);
    list->add("musliMaxMultPar", fMaxMult);
    list->add("musliNumParamsEneFitPar", fNumParamsEneFit);
    list->add("musliNumParamsPosFitPar", fNumParamsPosFit);
    list->add("musliNumParamsMultHitPar", fNumParamsMultHit);

    fIn_use->Set(fNumGroupsAnodes);
    list->add("musliInUsePar", *fIn_use);

    const auto addArray = [list](const char* name, TArrayF& params, Int_t size)
    {
        LOG(info) << "Array size of " << name << ": " << size;
        params.Set(size);
        list->add(name, params);
    };
    addArray("musliEneCalPar", *fEneCalParams, fNumGroupsAnodes * fNumParamsEneFit);
    addArray("musliPosCalPar", *fPosCalParams, fNumGroupsAnodes * fNumParamsPosFit);
    addArray("musliMultHitCalPar", *fMultHitCalParams, fNumGroupsAnodes * fNumParamsMultHit);
}

// ----  Method getParams ------------------------------------------------------
Bool_t R3BMusliCalPar::getParams(FairParamList* list)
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

    if (!fill("musliNumSignalsPar", &fNumSignals) || !fill("musliNumGroupsAnodesPar", &fNumGroupsAnodes) ||
        !fill("musliMaxMultPar", &fMaxMult) || !fill("musliNumParamsEneFitPar", &fNumParamsEneFit) ||
        !fill("musliNumParamsPosFitPar", &fNumParamsPosFit))
    {
        return kFALSE;
    }

    fIn_use->Set(fNumGroupsAnodes);
    if (!fill("musliInUsePar", fIn_use))
    {
        return kFALSE;
    }

    fEneCalParams->Set(fNumGroupsAnodes * fNumParamsEneFit);
    if (!fill("musliEneCalPar", fEneCalParams))
    {
        return kFALSE;
    }

    fPosCalParams->Set(fNumGroupsAnodes * fNumParamsPosFit);
    if (!fill("musliPosCalPar", fPosCalParams))
    {
        return kFALSE;
    }

    if (!fill("musliNumParamsMultHitPar", &fNumParamsMultHit))
    {
        return kFALSE;
    }

    fMultHitCalParams->Set(fNumGroupsAnodes * fNumParamsMultHit);
    return fill("musliMultHitCalPar", fMultHitCalParams);
}

// ----  Method print ----------------------------------------------------------
void R3BMusliCalPar::print() { printParams(); }

// ----  Method printParams ----------------------------------------------------
void R3BMusliCalPar::printParams()
{
    R3BLOG(info, "Nb of musli signals: " << fNumSignals);
    R3BLOG(info, "Nb of musli groups anodes signals: " << fNumGroupsAnodes);
    R3BLOG(info, "Nb of musli Max. multiplicity per anode: " << fMaxMult);

    R3BLOG(info, "Musli anode parameters for energy calibration");
    R3BLOG(info, "Nb of energy parameter per signal: " << fNumParamsEneFit);
    PrintFitParams(*fEneCalParams, fNumGroupsAnodes, fNumParamsEneFit);

    R3BLOG(info, "Musli anode parameters for position calibration");
    R3BLOG(info, "Nb of position parameter per signal: " << fNumParamsPosFit);
    PrintFitParams(*fPosCalParams, fNumGroupsAnodes, fNumParamsPosFit);

    R3BLOG(info, "Musli anode parameters for multi hit calibration");
    R3BLOG(info, "Nb of multi hit parameter per signal: " << fNumParamsMultHit);
    PrintFitParams(*fMultHitCalParams, fNumGroupsAnodes, fNumParamsMultHit);
}

ClassImp(R3BMusliCalPar)
