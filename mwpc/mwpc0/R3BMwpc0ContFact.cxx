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

#include "R3BMwpc0ContFact.h"
#include "R3BLogger.h"
#include "R3BMwpc0CalPar.h"
#include "R3BTGeoPar.h"

#include <FairRuntimeDb.h>

#include <string_view>

static R3BMwpc0ContFact gR3BMwpc0ContFact;

R3BMwpc0ContFact::R3BMwpc0ContFact()
{
    // Constructor (called when the library is loaded)
    fName = "R3BMwpc0ContFact";
    fTitle = "Factory for parameter containers in libR3BMwpc0";
    setAllContainers();
    FairRuntimeDb::instance()->addContFactory(this);
}

void R3BMwpc0ContFact::setAllContainers()
{
    const auto addContainer = [this](const char* name, const char* title, const char* context)
    {
        auto* container = new FairContainer(name, title, context); // owned by the list of containers
        container->addContext(context);
        containers->Add(container);
    };

    addContainer("mwpc0CalPar", "Mwpc0 Cal Parameters", "Mwpc0CalParContext");
    addContainer("Mwpc0GeoPar", "Mwpc0 geometry parameters", "GeometryParameterContext");
}

FairParSet* R3BMwpc0ContFact::createContainer(FairContainer* container)
{
    const std::string_view name = container->GetName();
    R3BLOG(info, "Create container name: " << name);

    const auto fullName = container->getConcatName();
    if (name == "mwpc0CalPar")
    {
        return new R3BMwpc0CalPar(fullName.Data(), container->GetTitle(), container->getContext());
    }
    if (name == "Mwpc0GeoPar")
    {
        return new R3BTGeoPar(fullName.Data(), container->GetTitle(), container->getContext());
    }
    return nullptr;
}

ClassImp(R3BMwpc0ContFact)
