#include "SteppingAction.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4Electron.hh"
#include "G4SystemOfUnits.hh"
#include <fstream>

// Open CSV once
static std::ofstream csvFile("secondaries.csv");
static bool headerWritten = false;

void SteppingAction::UserSteppingAction(const G4Step* step) {
  if (!headerWritten) {
    csvFile << "x_mm, y_mm, z_mm, t_ps, energy_eV\n";
    headerWritten = true;
  }

  const G4Track* track = step->GetTrack();

  // Only log secondary electrons on their very first step
  if (track->GetDefinition() == G4Electron::Definition() &&
      track->GetParentID() > 0 &&
      track->GetCurrentStepNumber() == 1) {

    auto pos = step->GetPreStepPoint()->GetPosition();
    double t = step->GetPreStepPoint()->GetGlobalTime();
    double ekin = step->GetPreStepPoint()->GetKineticEnergy();

    csvFile << pos.x() / mm << ","
            << pos.y() / mm << ","
            << pos.z() / mm << ","
            << t / ps << ","
            << ekin / eV << "\n";
  }
}
