#include "DetectorConstruction.hh"
#include "ActionInitialization.hh"

#include "G4RunManagerFactory.hh"
#include "G4UImanager.hh"
#include "G4PhysListFactory.hh"
#include "G4ProductionCutsTable.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"

int main(int argc, char** argv)
{
  // Detect interactive mode
  G4UIExecutive* ui = nullptr;
  if (argc == 1){
    ui = new G4UIExecutive(argc, argv);
  }

  // Force single-threaded mode
  auto* runManager =
    G4RunManagerFactory::CreateRunManager(G4RunManagerType::SerialOnly);

  runManager->SetUserInitialization(new B1::DetectorConstruction());

  // Register EM physics
  G4PhysListFactory factory;
  G4VModularPhysicsList* physicsList = factory.GetReferencePhysList("FTFP_BERT_LIV");
  physicsList->SetVerboseLevel(1);
  runManager->SetUserInitialization(physicsList);
  
  // Lower minimum production cut to 100 eV so low-energy secondary electrons are created
  G4ProductionCutsTable::GetProductionCutsTable()->SetEnergyRange(100 * eV, 100 * GeV);

  // Register PrimaryGeneratorAction and SteppingAction
  runManager->SetUserInitialization(new B1::ActionInitialization);

  G4VisManager* visManager = new G4VisExecutive;
  visManager->Initialize();

  G4UImanager* UImanager = G4UImanager::GetUIpointer();

  if (!ui) {
    G4String command = "/control/execute ";
    G4String fileName = argv[1];
    UImanager->ApplyCommand(command + fileName);
  }
  else {
    UImanager->ApplyCommand("/control/execute init_vis.mac");
    ui->SessionStart();
    delete ui;
  }

  delete visManager;
  delete runManager;
  return 0;
}
