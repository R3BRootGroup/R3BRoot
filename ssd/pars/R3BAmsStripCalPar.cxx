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
// -----         R3BAmsStripCalPar source file                  -----
// -----         Created 29/05/18  by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------------

#include "R3BAmsStripCalPar.h"
#include "R3BLogger.h"

#include <FairLogger.h>
#include <FairParamList.h>

// ---- Standard Constructor ---------------------------------------------------
R3BAmsStripCalPar::R3BAmsStripCalPar(const char* name, const char* title, const char* context)
    : FairParGenericSet(name, title, context)
{
    fStripCalParams = new TArrayF(fNumDets * fNumStrips * fNumParamsFit); // 1024 strips * 3 calibration parameters
}

// ----  Destructor ------------------------------------------------------------
R3BAmsStripCalPar::~R3BAmsStripCalPar() { delete fStripCalParams; }

// ----  Method clear ----------------------------------------------------------
void R3BAmsStripCalPar::clear()
{
    status = kFALSE;
    resetInputVersions();
}

// ----  Method putParams ------------------------------------------------------
void R3BAmsStripCalPar::putParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(error, "Could not find FairParamList");
        return;
    }

    const auto array_size = fNumDets * fNumStrips * fNumParamsFit;
    R3BLOG(info, "Array Size: " << array_size);
    fStripCalParams->Set(array_size);

    list->add("amsStripCalPar", *fStripCalParams);
    list->add("amsDetNumberPar", fNumDets);
    list->add("amsStripNumberPar", fNumStrips);
    list->add("amsStripSNumberPar", fNumStripsS);
    list->add("amsStripKNumberPar", fNumStripsK);
    list->add("amsStripParamsFitPar", fNumParamsFit);
}

// ----  Method getParams ------------------------------------------------------
Bool_t R3BAmsStripCalPar::getParams(FairParamList* list)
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
        R3BLOG_IF(error, !found, "Could not initialize " << name);
        return found;
    };

    if (!fill("amsDetNumberPar", &fNumDets) || !fill("amsStripNumberPar", &fNumStrips) ||
        !fill("amsStripSNumberPar", &fNumStripsS) || !fill("amsStripKNumberPar", &fNumStripsK) ||
        !fill("amsStripParamsFitPar", &fNumParamsFit))
    {
        return kFALSE;
    }

    const auto array_size = fNumDets * fNumStrips * fNumParamsFit;
    R3BLOG(info, "Array Size: " << array_size);
    fStripCalParams->Set(array_size);
    return fill("amsStripCalPar", fStripCalParams);
}

// ----  Method print ----------------------------------------------------------
void R3BAmsStripCalPar::print() { printParams(); }

// ----  Method printParams ----------------------------------------------------
void R3BAmsStripCalPar::printParams()
{
    R3BLOG(info, "ams strip Parameters: ");
    for (Int_t d = 0; d < fNumDets; d++)
    {
        LOG(info) << "AMS detector number: " << d;
        for (Int_t i = 0; i < fNumStrips; i++)
        {
            LOG(info) << "AMS Strip number: " << i;
            for (Int_t j = 0; j < fNumParamsFit; j++)
            {
                LOG(info) << "FitParam(" << j
                          << ") = " << fStripCalParams->GetAt(d * fNumParamsFit * fNumStrips + i * fNumParamsFit + j);
            }
        }
    }
}

ClassImp(R3BAmsStripCalPar)
