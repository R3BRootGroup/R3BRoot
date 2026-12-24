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

#include "R3BEventManagerEditor.h"
#include "R3BEventManager.h"

#include <TGButton.h>

R3BEventManagerEditor::R3BEventManagerEditor(const TGWindow* parent,
                                             Int_t width,
                                             Int_t height,
                                             UInt_t options,
                                             Pixel_t back)
    : TGedFrame(parent, width, height, options | kVerticalFrame, back)
    , fManager(R3BEventManager::Instance())
{
    MakeTitle("R3BEventManager Editor");

    // The frames are owned by ROOT's GUI
    auto* infoFrame = CreateEditorTabSubFrame("R3B");
    auto* optionsFrame = new TGCompositeFrame(infoFrame, 250, 10, kVerticalFrame | kFixedWidth | kOwnBackground);

    fScaleE = new TGCheckButton(optionsFrame, "Scale by Energy");
    fScaleE->Connect("Toggled(Bool_t)", "R3BEventManagerEditor", this, "DoScaleE()");
    optionsFrame->AddFrame(fScaleE, new TGLayoutHints(kLHintsTop, 3, 1, 1, 0));

    infoFrame->AddFrame(optionsFrame, new TGLayoutHints(kLHintsTop, 0, 0, 2, 0));
}

void R3BEventManagerEditor::SetModel(TObject* obj)
{
    fManager = dynamic_cast<R3BEventManager*>(obj);
    if (fManager)
    {
        fScaleE->SetState(fManager->IsScaleByEnergy() ? kButtonDown : kButtonUp);
    }
}

void R3BEventManagerEditor::DoScaleE()
{
    if (fManager)
    {
        fManager->SetScaleByEnergy(fScaleE->IsOn());
    }
}

ClassImp(R3BEventManagerEditor)
