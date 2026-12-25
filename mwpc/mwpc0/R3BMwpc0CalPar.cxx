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

// --------------------------------------------------------------------
// -----                     R3BMwpc0CalPar                       -----
// -----         Created 7/10/2019 by G. García Jiménez           -----
// --------------------------------------------------------------------

#include "R3BMwpc0CalPar.h"
#include "R3BLogger.h"
#include "R3BMwpcPedestals.h"

// ---- Standard Constructor ---------------------------------------------------
R3BMwpc0CalPar::R3BMwpc0CalPar(const char* name, const char* title, const char* context)
    : FairParGenericSet(name, title, context)
{
    fPadCalParams = new TArrayF((fNumPadsX + fNumPadsY) * fNumParamsFit);
}

// ----  Destructor ------------------------------------------------------------
R3BMwpc0CalPar::~R3BMwpc0CalPar() { delete fPadCalParams; }

// ----  Method clear ----------------------------------------------------------
void R3BMwpc0CalPar::clear()
{
    status = kFALSE;
    resetInputVersions();
}

// ----  Method putParams ------------------------------------------------------
void R3BMwpc0CalPar::putParams(FairParamList* list)
{
    R3BLOG(info, "called");
    R3B::Mwpc::PutCalParams(list, "mwpc0", *fPadCalParams, fNumPadsX, fNumPadsY, fNumParamsFit);
}

// ----  Method getParams ------------------------------------------------------
Bool_t R3BMwpc0CalPar::getParams(FairParamList* list)
{
    R3BLOG(info, "called");
    return R3B::Mwpc::GetCalParams(list, "mwpc0", *fPadCalParams, fNumPadsX, fNumPadsY, fNumParamsFit);
}

// ----  Method printParams ----------------------------------------------------
void R3BMwpc0CalPar::printParams()
{
    R3BLOG(info, "MWPC0 Calibration Parameters");
    R3B::Mwpc::PrintCalParams(*fPadCalParams, fNumPadsX, fNumPadsY, fNumParamsFit, false);
}

ClassImp(R3BMwpc0CalPar)
