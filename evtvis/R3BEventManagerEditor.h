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

#pragma once

#include <TGedFrame.h>

class R3BEventManager;
class TGCheckButton;

/** Editor for the R3B-specific options of R3BEventManager. ROOT finds it by its name ("<class>Editor").
 ** Event navigation is provided by the editor of the base class, FairEventManagerEditor. **/
class R3BEventManagerEditor : public TGedFrame
{
  public:
    explicit R3BEventManagerEditor(const TGWindow* parent = nullptr,
                                   Int_t width = 170,
                                   Int_t height = 30,
                                   UInt_t options = kChildFrame,
                                   Pixel_t back = GetDefaultFrameBackground());
    ~R3BEventManagerEditor() override = default;

    R3BEventManagerEditor(const R3BEventManagerEditor&) = delete;
    R3BEventManagerEditor& operator=(const R3BEventManagerEditor&) = delete;

    void SetModel(TObject* obj) override;

    /** Slot of the "Scale by Energy" button. It is applied to the next event drawn. **/
    void DoScaleE();

  private:
    R3BEventManager* fManager = nullptr;
    TGCheckButton* fScaleE = nullptr;

    ClassDefOverride(R3BEventManagerEditor, 0);
};
