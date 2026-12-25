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
// -----          R3BMusicContFact source file                    -----
// -----     Created 24/11/19  by J.L. Rodriguez-Sanchez          -----
// --------------------------------------------------------------------
//
//  R3BMusicContFact
//
//  Factory for the parameter containers in libR3BMusic
//

#include "R3BMusicContFact.h"
#include "R3BLogger.h"
#include "R3BMusicCalPar.h"
#include "R3BMusicHitPar.h"
#include "R3BTGeoPar.h"

#include <FairRuntimeDb.h>

#include <string_view>

static R3BMusicContFact gR3BMusicContFact;

R3BMusicContFact::R3BMusicContFact()
{
    // Constructor (called when the library is loaded)
    fName = "R3BMusicContFact";
    fTitle = "Factory for parameter containers in libR3BMusic";
    setAllContainers();
    FairRuntimeDb::instance()->addContFactory(this);
}

void R3BMusicContFact::setAllContainers()
{
    const auto addContainer = [this](const char* name, const char* title, const char* context)
    {
        auto* container = new FairContainer(name, title, context); // owned by the list of containers
        container->addContext(context);
        containers->Add(container);
    };

    addContainer("musicCalPar", "MUSIC Cal Parameters", "MusicCalParContext");
    addContainer("musicHitPar", "MUSIC Hit Parameters", "MusicHitParContext");
    addContainer("MusicGeoPar", "Music geometry parameters", "GeometryParameterContext");
}

FairParSet* R3BMusicContFact::createContainer(FairContainer* container)
{
    const std::string_view name = container->GetName();
    R3BLOG(info, "Create container name: " << name);

    const auto fullName = container->getConcatName();
    const auto* title = container->GetTitle();
    const auto* context = container->getContext();

    if (name == "musicCalPar")
    {
        return new R3BMusicCalPar(fullName.Data(), title, context);
    }
    if (name == "musicHitPar")
    {
        return new R3BMusicHitPar(fullName.Data(), title, context);
    }
    if (name == "MusicGeoPar")
    {
        return new R3BTGeoPar(fullName.Data(), title, context);
    }
    return nullptr;
}

ClassImp(R3BMusicContFact)
