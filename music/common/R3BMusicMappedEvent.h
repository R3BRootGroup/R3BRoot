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

// ------------------------------------------------------------
// -----                R3BMusicMappedEvent               -----
// -----    Created 25/12/26 by J.L. Rodriguez-Sanchez    -----
// ------------------------------------------------------------

// ----------------------------------------------------------------------
// Data of one event at MAPPED level, shared by the calibration tasks
// ----------------------------------------------------------------------

/**
 * Hits of one event at MAPPED level, sorted by anode.
 *
 * The MusicMappedData array contains all the hits of the event in a single list. This class
 * reads that list once and groups the hits by signal: one group for each anode, one for Tref
 * and one for the trigger. The hits of each group keep the order in which they were stored.
 *
 * It is a helper for the calibration tasks, which create one object per event. It is not a data
 * class: it is not written to the output file and it does not need a dictionary.
 *
 * Numbering of the signals, for 8 anodes:
 *   - in the data (R3BMusicMappedData): 1 to 8 for the anodes, 9 for Tref and 10 for the trigger
 *   - in GetHits(): from 0 to 7, only for the anodes
 *
 * The hits with a wrong number are skipped and a message is printed.
 */

#pragma once

#include "R3BLogger.h"
#include "R3BMusicLayout.h"
#include "R3BMusicMappedData.h"

#include <Rtypes.h>
#include <TClonesArray.h>

#include <vector>

namespace R3B::Music
{
    struct RawHit
    {
        Double_t energy;
        Double_t time;
    };

    // Hits of all the signals in one event, in the same order as they were stored
    class MappedEvent
    {
      public:
        MappedEvent(const TClonesArray& items, int nbAnodes)
            : fNbAnodes(nbAnodes)
            , fSignals(nbAnodes + NbAnodesRef)
        {
            for (int i = 0; i < items.GetEntriesFast(); i++)
            {
                const auto* item = dynamic_cast<const R3BMusicMappedData*>(items.At(i));
                if (!item)
                {
                    continue;
                }
                if (!IsValidAnode(item->GetAnodeID(), static_cast<int>(fSignals.size())))
                {
                    continue;
                }
                fSignals[item->GetAnodeID() - 1].push_back(
                    { static_cast<Double_t>(item->GetEnergy()), static_cast<Double_t>(item->GetTime()) });
            }
        }

        // Tref and trigger with only one hit
        [[nodiscard]] bool HasReferences() const
        {
            return fSignals[fNbAnodes].size() == 1 && fSignals[fNbAnodes + 1].size() == 1;
        }

        // Only for events with references
        [[nodiscard]] Double_t GetTref() const { return fSignals[fNbAnodes].front().time; }

        // anode is 0-based
        [[nodiscard]] const std::vector<RawHit>& GetHits(int anode) const { return fSignals[anode]; }

      private:
        int fNbAnodes;
        std::vector<std::vector<RawHit>> fSignals;
    };
} // namespace R3B::Music
