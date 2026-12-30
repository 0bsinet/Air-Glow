#include "SteppingAction.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4Electron.hh"
#include "G4SystemOfUnits.hh"
#include <fstream>

// Open CSV once
static std::ofstream csvFile("secondaries.csv");
static bool headerWritten = false;

namespace B1 {

SteppingAction::SteppingAction(EventAction* eventAction)
    : fEventAction(eventAction) {}

void SteppingAction::UserSteppingAction(const G4Step* step) {
  if (!headerWritten) {
    csvFile << "x_mm, y_mm, z_mm, t_ps, energy_eV\n";
    headerWritten = true;
  }

  const auto* secondaries = step->GetSecondaryInCurrentStep();
  if (!secondaries) return;

  for (const auto* secondary : *secondaries) {
    if (secondary->GetDefinition() != G4Electron::Definition()) continue;
  
    const auto pos = secondary->GetPosition();
    const double t = secondary->GetGlobalTime();
    const double energy = secondary->GetKineticEnergy();

    csvFile << pos.x() / mm << ","
            << pos.y() / mm << ","
            << pos.z() / mm << ","
            << t / ps << ","
            << energy / eV << "\n";
  }
}

} // B1
