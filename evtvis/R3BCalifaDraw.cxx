/******************************************************************************
 *   Copyright (C) 2026 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2026 Members of R3B Collaboration                          *
 *                                                                            *
 *             This software is distributed under the terms of the            *
 *                 GNU General Public Licence (GPL) version 3,                *
 *                    copied verbatim in the file "LICENSE".                  *
 *                                                                            *
 * In applying this license GSI does not waive the privileges and immunities  *
 * granted to it by virtue of its status as an Intergovernmental Organization *
 * or submit itself to any jurisdiction.                                      *
 ******************************************************************************/

#include "R3BCalifaDraw.h"

#include <FairLogger.h>
#include <TEveElement.h>
#include <TEveGeoShape.h>
#include <TEveManager.h>
#include <TEveScene.h>
#include <TEveUtil.h>
#include <TGeoArb8.h>
#include <TGeoMatrix.h>
#include <TGeoNode.h>
#include <TGeoVolume.h>
#include <TString.h>

#include <memory>

void R3BCalifaDraw::AddToScene(TGeoVolume& top, TEveManager& viewer)
{
    constexpr auto name = "CALIFA alveoli";
    if (viewer.GetGlobalScene()->FindChild(name))
        return;

    auto shells = std::make_unique<TEveElementList>(name);
    TGeoIterator nodes(&top);
    while (auto* node = nodes())
    {
        auto* volume = node->GetVolume();
        if (!TString(volume->GetName()).BeginsWith("Alveolus_"))
            continue;

        const auto* parent = nodes.GetNode(nodes.GetLevel() - 1);
        const auto* container = parent ? parent->GetVolume() : &top;
        if (TString(container->GetName()) != "CalifaWorld")
            continue;

        auto* alveolus = dynamic_cast<TGeoArb8*>(volume->GetShape());
        if (!alveolus)
            continue;

        const TGeoHMatrix placement(*nodes.GetCurrentMatrix());

        // EVE owns the copies of the shapes used in the overlay
        TEveGeoManagerHolder displayGeometry(TEveGeoShape::GetGeoMangeur());
        auto shell = std::make_unique<TEveGeoShape>(node->GetName());
        shell->SetShape(new TGeoArb8(alveolus->GetDz(), alveolus->GetVertices()));
        shell->SetTransMatrix(placement);
        shell->SetMainColor(volume->GetLineColor());
        shell->SetMainTransparency(5);
        shells->AddElement(shell.get());
        shell.release();
    }

    if (!shells->HasChildren())
    {
        LOG(warn) << "No CALIFA alveoli were found below CalifaWorld.";
        return;
    }

    viewer.AddGlobalElement(shells.get());
    shells.release();
    viewer.Redraw3D();
}
