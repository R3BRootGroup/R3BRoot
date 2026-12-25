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

// ----------------------------------------------------------------
// -----        R3BAmsMappingPar source file                  -----
// -----    Created 20/01/20  by J.L. Rodriguez-Sanchez       -----
// -----    for the info from the lookup table                -----
// ----------------------------------------------------------------

#include "R3BAmsMappingPar.h"
#include "R3BLogger.h"

#include <FairLogger.h>
#include <FairParamList.h>

// ---- Standard Constructor ---------------------------------------------------
R3BAmsMappingPar::R3BAmsMappingPar(const TString& name, const TString& title, const TString& context)
    : FairParGenericSet(name, title, context)
{
    fSam = new TArrayI(fNumDet);
    fGtb = new TArrayI(fNumDet);
    fSiderem = new TArrayI(fNumDet);
    fDistance2target = new TArrayF(fNumDet);
    fAngleTheta = new TArrayF(fNumDet);
    fOffsetY = new TArrayF(fNumDet);
}

// ----  Destructor ------------------------------------------------------------
R3BAmsMappingPar::~R3BAmsMappingPar()
{
    delete fSam;
    delete fGtb;
    delete fSiderem;
    delete fDistance2target;
    delete fAngleTheta;
    delete fOffsetY;
}

// ----  Method clear ----------------------------------------------------------
void R3BAmsMappingPar::clear()
{
    status = kFALSE;
    resetInputVersions();
}

// ----  Method putParams ------------------------------------------------------
void R3BAmsMappingPar::putParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(error, "Could not find FairParamList");
        return;
    }

    const auto add = [&](const char* name, auto& values)
    {
        values.Set(fNumDet);
        list->add(name, values);
    };

    list->add("amsGeoPar", fGeo);
    list->add("amsDetPar", fNumDet);
    add("amsSamPar", *fSam);
    add("amsGtbPar", *fGtb);
    add("amsSideremPar", *fSiderem);
    add("amsDistance2targetPar", *fDistance2target);
    add("amsAngleThetaPar", *fAngleTheta);
    add("amsOffsetYPar", *fOffsetY);
}

// ----  Method getParams ------------------------------------------------------
Bool_t R3BAmsMappingPar::getParams(FairParamList* list)
{
    R3BLOG(info, "called");
    if (!list)
    {
        R3BLOG(error, "Could not find FairParamList");
        return kFALSE;
    }

    const auto fill = [&](const char* name, auto* value)
    {
        const bool found = list->fill(name, value);
        R3BLOG_IF(error, !found, "Could not initialize " << name);
        return found;
    };
    const auto fillArray = [&](const char* name, auto* values)
    {
        values->Set(fNumDet);
        return fill(name, values);
    };

    return fill("amsGeoPar", &fGeo) && fill("amsDetPar", &fNumDet) && fillArray("amsSamPar", fSam) &&
           fillArray("amsGtbPar", fGtb) && fillArray("amsSideremPar", fSiderem) &&
           fillArray("amsDistance2targetPar", fDistance2target) && fillArray("amsAngleThetaPar", fAngleTheta) &&
           fillArray("amsOffsetYPar", fOffsetY);
}

// ----  Method print ----------------------------------------------------------
void R3BAmsMappingPar::print() { printParams(); }

// ----  Method printParams ----------------------------------------------------
void R3BAmsMappingPar::printParams()
{
    R3BLOG(info, "AMS Mapping Parameters for Geometry " << fGeo << ": ");
    LOG(info) << "Detector Sam     Gtb Siderem Distance_to_target Angle_theta Offset_Y";
    for (Int_t i = 0; i < fNumDet; i++)
    {
        LOG(info) << i + 1 << "\t" << fSam->GetAt(i) << "\t" << fGtb->GetAt(i) << "\t" << fSiderem->GetAt(i) << "\t"
                  << fDistance2target->GetAt(i) << "\t\t" << fAngleTheta->GetAt(i) << "\t" << fOffsetY->GetAt(i);
    }
}

ClassImp(R3BAmsMappingPar)
