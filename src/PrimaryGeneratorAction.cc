/// \file PrimaryGeneratorAction.cc
/// \brief Implementation of the B1::PrimaryGeneratorAction class

#include "PrimaryGeneratorAction.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"

namespace B1 {

PrimaryGeneratorAction::PrimaryGeneratorAction() {
  fParticleGun = new G4ParticleGun(1);
  auto* electron = G4ParticleTable::GetParticleTable()->FindParticle("e-");
  fParticleGun->SetParticleDefinition(electron);
  fParticleGun->SetParticleEnergy(200.0 * MeV); // CLEAR beam energy
  fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));
}

PrimaryGeneratorAction::~PrimaryGeneratorAction() { delete fParticleGun; }

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event) {
  double sigma_r = 1.0 * mm;
  double sigma_t = 1.0 * ps;

  double x0 = G4RandGauss::shoot(0.0, sigma_r);
  double y0 = G4RandGauss::shoot(0.0, sigma_r);
  double z0 = -0.5 * m; // Start 0.5 m upstream of center
  double t0 = G4RandGauss::shoot(0.0, sigma_t);

  fParticleGun->SetParticlePosition(G4ThreeVector(x0, y0, z0));
  fParticleGun->SetParticleTime(t0);
  fParticleGun->GeneratePrimaryVertex(event);
}

}  // namespace B1

