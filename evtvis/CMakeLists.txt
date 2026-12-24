##############################################################################
#   Copyright (C) 2019 GSI Helmholtzzentrum für Schwerionenforschung GmbH    #
#   Copyright (C) 2019-2026 Members of R3B Collaboration                     #
#                                                                            #
#             This software is distributed under the terms of the            #
#                 GNU General Public Licence (GPL) version 3,                #
#                    copied verbatim in the file "LICENSE".                  #
#                                                                            #
# In applying this license GSI does not waive the privileges and immunities  #
# granted to it by virtue of its status as an Intergovernmental Organization #
# or submit itself to any jurisdiction.                                      #
##############################################################################

set(SRCS
    R3BEventManager.cxx
    R3BEventManagerEditor.cxx
    R3BCalifaDraw.cxx
    R3BMCTracks.cxx
    R3BIonName.cxx)

set(HEADERS
    R3BEventManager.h
    R3BEventManagerEditor.h
    R3BCalifaDraw.h
    R3BMCTracks.h
    R3BIonName.h)

add_library_with_dictionary(
    LIBNAME
    R3BEvtVis
    LINKDEF
    EventDisplayLinkDef.h
    HEADERS
    ${HEADERS}
    SRCS
    ${SRCS}
    INCLUDEDIRS
    ${CMAKE_CURRENT_SOURCE_DIR}
    DEPENDENCIES
    ROOT::Eve
    ROOT::Geom
    FairRoot::EventDisplay
    R3BBase)

add_subdirectory(test)
