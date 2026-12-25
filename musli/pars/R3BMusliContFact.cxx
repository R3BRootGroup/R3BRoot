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

//
//  R3BMusliContFact
//
//  Factory for the parameter containers in libR3BMusli
//

#include "R3BMusliContFact.h"
#include "R3BLogger.h"
#include "R3BMusliCalPar.h"
#include "R3BMusliHitPar.h"
#include "R3BTGeoPar.h"

#include <FairRuntimeDb.h>

#include <string_view>

static R3BMusliContFact gR3BMusliContFact;

R3BMusliContFact::R3BMusliContFact()
{
    // Constructor (called when the library is loaded)
    fName = "R3BMusliContFact";
    fTitle = "Factory for parameter containers in libR3BMusli";
    setAllContainers();
    FairRuntimeDb::instance()->addContFactory(this);
}

void R3BMusliContFact::setAllContainers()
{
    const auto addContainer = [this](const char* name, const char* title, const char* context)
    {
        auto* container = new FairContainer(name, title, context); // owned by the list of containers
        container->addContext(context);
        containers->Add(container);
    };

    addContainer("musliCalPar", "MUSLI Cal Parameters", "MusliCalParContext");
    addContainer("musliHitPar", "MUSLI Hit Parameters", "MusliHitParContext");
    addContainer("MusliGeoPar", "Musli geometry parameters", "GeometryParameterContext");
}

FairParSet* R3BMusliContFact::createContainer(FairContainer* container)
{
    const std::string_view name = container->GetName();
    R3BLOG(info, name);

    const auto fullName = container->getConcatName();
    const auto* title = container->GetTitle();
    const auto* context = container->getContext();

    if (name == "musliCalPar")
    {
        return new R3BMusliCalPar(fullName.Data(), title, context);
    }
    if (name == "musliHitPar")
    {
        return new R3BMusliHitPar(fullName.Data(), title, context);
    }
    if (name == "MusliGeoPar")
    {
        return new R3BTGeoPar(fullName.Data(), title, context);
    }
    return nullptr;
}

ClassImp(R3BMusliContFact)
