/******************************************************************************
 *   Copyright (C) 2023 GSI Helmholtzzentrum für Schwerionenforschung GmbH    *
 *   Copyright (C) 2023-2025 Members of R3B Collaboration                     *
 *                                                                            *
 *             This software is distributed under the terms of the            *
 *                 GNU General Public Licence (GPL) version 3,                *
 *                    copied verbatim in the file "LICENSE".                  *
 *                                                                            *
 * In applying this license GSI does not waive the privileges and immunities  *
 * granted to it by virtue of its status as an Intergovernmental Organization *
 * or submit itself to any jurisdiction.                                      *
 ******************************************************************************/

#include "./helper_neuland_geometry.C"
#include "TGeoManager.h"
#include "TMath.h"
#include <iomanip>
#include <iostream>

/**
 ** Comments:
 ** - nPlanes = 26 corresponds to 13 double planes
 ** - geoTag v2021.3 represents the standard configuration used for
 **   experiments S455, S467, S473, S494, S515
 ** - geoTag v2022.5 represents the standard configuration in use since May 2022
 **   for experiments S509, S522, S091, S118 and G249
 **/

void create_neuland_geo(const Int_t nPlanes = 26 /*, const TString geoTag = "v2022.5"*/)
{
    new FairGeoLoader("TGeo", "FairGeoLoader");
    gGeoManager->SetName("NEULANDgeom");

    TGeoVolume* volPaddle = BuildPaddleVolume();
    TGeoRotation* rot0 = nullptr;
    TGeoRotation* rot90 = new TGeoRotation();
    rot90->RotateZ(90.);

    TGeoVolume* volNeuland = new TGeoVolumeAssembly("volNeuland");
    Int_t nindex = 0, nPlane = 0;
    for (Double_t b = -nPlanes * gPaddleDistance + gPaddleDistance; b < nPlanes * gPaddleDistance;
         b += gPaddleDistance * 2)
    {
        nPlane++;
        for (Double_t a = -gPaddlesPerPlane * gPaddleDistance + gPaddleDistance; a < gPaddleDistance * gPaddlesPerPlane;
             a += gPaddleDistance * 2)
        {
            nindex++;
            if (nPlane % 2 == 1)
            {
                volNeuland->AddNode(volPaddle, nindex, new TGeoTranslation(0, a, b));
            }
            else
            {
                volNeuland->AddNode(volPaddle, nindex, new TGeoCombiTrans(a, 0, b, rot90));
            }
        }
    }

    TGeoVolume* top = new TGeoVolumeAssembly("TOP");
    gGeoManager->SetTopVolume(top);
    top->AddNode(volNeuland, 1, new TGeoCombiTrans(0., 0., 0., rot0));

    // ---------------   Finish   -----------------------------------------------
    gGeoManager->CloseGeometry();
    gGeoManager->CheckOverlaps(0.001);
    gGeoManager->PrintOverlaps();
    gGeoManager->Test();

    // -------   Geometry file name (output)   ----------------------------------
    TString geoFileName = TString::Format("%s/geometry/neuland_v3_%ddp.geo.root",
                                          TString(gSystem->Getenv("VMCWORKDIR")).Data(),
                                          // geoTag.Data(),
                                          nPlanes / 2);
    TFile geoFile(geoFileName, "RECREATE");
    top->Write();
    geoFile.Close();

    std::cout << std::endl;
    std::cout << "Done. " << nindex << " Paddles in " << nPlane << " Planes" << std::endl;
    std::cout << std::endl;
    std::cout << "\033[34m Creating geometry:\033[0m "
              << "\033[33m" << geoFileName << " \033[0m" << std::endl;
    std::cout << "Macro finished successfully." << std::endl;
}
