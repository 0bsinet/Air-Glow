/// \file DetectorConstruction.cc
/// \brief Implementation of the B1::DetectorConstruction class

#include "DetectorConstruction.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"

namespace B1 {

G4VPhysicalVolume* DetectorConstruction::Construct() {
  G4NistManager* nist = G4NistManager::Instance();
  G4Material* airMat = nist->FindOrBuildMaterial("G4_AIR");

  // 1m x 1m x 2m box filled with air
  auto* solidWorld = new G4Box("World", 0.5*m, 0.5*m, 1.0*m);
  auto* logicWorld = new G4LogicalVolume(solidWorld, airMat, "World");
  fScoringVolume = logicWorld;
  auto* physWorld = new G4PVPlacement(
    nullptr, G4ThreeVector(), logicWorld, "World", nullptr, false, 0, true);

  return physWorld;
}

}  // namespace B1

