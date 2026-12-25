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

#include "R3BMwpc1ContFact.h"
#include "R3BLogger.h"
#include "R3BMwpc1CalPar.h"
#include "R3BTGeoPar.h"

#include <FairRuntimeDb.h>

#include <string_view>

static R3BMwpc1ContFact gR3BMwpc1ContFact;

R3BMwpc1ContFact::R3BMwpc1ContFact()
{
    // Constructor (called when the library is loaded)
    fName = "R3BMwpc1ContFact";
    fTitle = "Factory for parameter containers in libR3BMwpc1";
    setAllContainers();
    FairRuntimeDb::instance()->addContFactory(this);
}

void R3BMwpc1ContFact::setAllContainers()
{
    const auto addContainer = [this](const char* name, const char* title, const char* context)
    {
        auto* container = new FairContainer(name, title, context); // owned by the list of containers
        container->addContext(context);
        containers->Add(container);
    };

    addContainer("mwpc1CalPar", "Mwpc1 Cal Parameters", "Mwpc1CalParContext");
    addContainer("Mwpc1GeoPar", "Mwpc1 geometry parameters", "GeometryParameterContext");
}

FairParSet* R3BMwpc1ContFact::createContainer(FairContainer* container)
{
    const std::string_view name = container->GetName();
    R3BLOG(info, "Create container name: " << name);

    const auto fullName = container->getConcatName();
    if (name == "mwpc1CalPar")
    {
        return new R3BMwpc1CalPar(fullName.Data(), container->GetTitle(), container->getContext());
    }
    if (name == "Mwpc1GeoPar")
    {
        return new R3BTGeoPar(fullName.Data(), container->GetTitle(), container->getContext());
    }
    return nullptr;
}

ClassImp(R3BMwpc1ContFact)
