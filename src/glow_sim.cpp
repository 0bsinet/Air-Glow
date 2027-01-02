#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <string>
#include <random>
#include <algorithm>
#include <vector>

#include "Garfield/MediumMagboltz.hh"
#include "Garfield/ComponentUser.hh"
#include "Garfield/Sensor.hh"
#include "Garfield/AvalancheMicroscopic.hh"

using namespace Garfield;

// CLEAR Bunch Parameters
const double Q_bunch = 1.0e-10;      // Total charge (0.1 nC)
const double sigma_r = 0.1;         // Beam width (cm)
const double sigma_t = 1.0e-3;      // Pulse duration (ns) 
const double c_cm_ns = 29.9792;     // Speed of light (cm/ns)
const double z_start = -50.0;       // Beam starting position (cm)
const double eps0_V_cm = 8.854e-14; // Permittivity of free space ( C / (V * cm))

// Global clock updated at every microscopic step
double g_current_time_ns = 0.0;

std::ofstream out337("glow_337.csv"); // N2 C 
std::ofstream out391("glow_391.csv"); // N2+ B 

constexpr int n2CExcitationLevel = 122;
constexpr int n2PlusBIonisationLevel = 6;

// Update the global clock as the electron moves through time
void handleStep(double, double, double, double t, double, double, double, double,
                bool, int) {
  g_current_time_ns = t;
}

// Moving Gaussian Bunch Electric Field: E(x, y, z, t)
void bunchField(const double x, const double y, const double z,
                double& ex, double& ey, double& ez) {
  const double r = std::hypot(x, y);
  if (r < 1e-7) {
    ex = ey = ez = 0.0;
    return;
  }

  // Spatially centered bunch field
  const double z_center = z_start + c_cm_ns * g_current_time_ns;
  const double dz = z - z_center;
  const double sigma_z = c_cm_ns * sigma_t;

  // Longitudinal Gaussian density factor
  const double lambda_z = (Q_bunch / (std::sqrt(2.0 * M_PI) * sigma_z)) * 
                           std::exp(-0.5 * (dz * dz) / (sigma_z * sigma_z));

  // Radial electric field magnitude (V/cm)
  const double Er = (lambda_z / (2 * M_PI * eps0_V_cm * r)) * 
                    (1.0 - std::exp(-0.5 * (r * r) / (sigma_r * sigma_r)));

  ex = Er * (x / r);
  ey = Er * (y / r);
  ez = 0.0;
}

// In the configured Magboltz table, term 122 is N2 C 3Pi, grouped over
// vibrational levels 0-4. It can feed the second-positive-system bands,
// including the 337.1 nm (0-0) band.
void handleInelastic(double x, double y, double z, double,
                     int type, int level, Medium*) {
  if (type == 4 && level == n2CExcitationLevel) {
    out337 << x * 10.0 << "," << y * 10.0 << "," << z * 10.0 << "\n";
  }
}

// Term 6 is ionisation to N2+ B 2Sigma (18.751 eV), which can feed
// the 391.4 nm first-negative-system (0-0) band.
void handleIonisation(double x, double y, double z, double,
                      int type, int level, Medium*) {
  if (type == 1 && level == n2PlusBIonisationLevel) {
    out391 << x * 10.0 << "," << y * 10.0 << "," << z * 10.0 << "\n";
  }
}

int main() {
  // Atmospheric air at 1 atm
  MediumMagboltz gas;
  gas.SetComposition("n2", 78.0, "o2", 21.0, "ar", 1.0);
  gas.SetTemperature(293.15);
  gas.SetPressure(760.0);
  gas.SetMaxElectronEnergy(1.0e4); // 10 keV
  std::cerr << "Initialising gas collision tables (max electron energy: "
            << gas.GetMaxElectronEnergy() << " eV)...\n" << std::flush;
  gas.Initialise(true);
  std::cerr << "Gas initialisation complete.\n" << std::flush;

  // Fail visibly if a Magboltz update changes the meanings or indices of
  // the selected cross-section terms.
  int n2Gas = -1;
  int collisionType = -1;
  std::string description;
  double energyLoss = 0.0;
  if (!gas.GetLevel(n2CExcitationLevel, n2Gas, collisionType,
                    description, energyLoss) ||
      n2Gas != 0 || collisionType != 4 ||
      description.find("C 3PI") == std::string::npos) {
    std::cerr << "Magboltz level " << n2CExcitationLevel
              << " is not the expected N2 C 3Pi excitation.\n";
    return 1;
  }

  int ionGas = -1;
  int ionCollisionType = -1;
  std::string ionDescription;
  double ionEnergyLoss = 0.0;
  if (!gas.GetLevel(n2PlusBIonisationLevel, ionGas, ionCollisionType,
                    ionDescription, ionEnergyLoss) ||
      ionGas != 0 || ionCollisionType != 1 ||
      ionDescription.find("IONISATION N2+ B2SIGMA") == std::string::npos) {
    std::cerr << "Magboltz level " << n2PlusBIonisationLevel
              << " is not the expected N2+ B 2Sigma ionisation.\n";
    return 1;
  }

  // Attach custom moving electric field to 1m x 1m x 2m box
  ComponentUser cmp;
  cmp.SetArea(-50.0, -50.0, -100.0, 50.0, 50.0, 100.0); // cm
  cmp.SetMedium(&gas);
  cmp.SetElectricField(bunchField);

  Sensor sensor;
  sensor.AddComponent(&cmp);

  // Configure microscopic electron tracker
  AvalancheMicroscopic aval;
  aval.SetSensor(&sensor);

  // Manage N2 excitations and 
  aval.SetUserHandleInelastic(handleInelastic);
  aval.SetUserHandleIonisation(handleIonisation);
  aval.SetUserHandleStep(handleStep);

  aval.EnableAvalancheSizeLimit(6000);

  out337 << "x_mm,y_mm,z_mm\n";
  out391 << "x_mm,y_mm,z_mm\n";

  // Read secondary electrons from Geant4's CSV file
  std::ifstream infile("secondaries.csv");
  std::string line;
  std::getline(infile, line);

  std::vector<std::string> inputLines;
  while (std::getline(infile, line)) {
    if (!line.empty()) inputLines.push_back(line);
  }

  // Randomly shuffle secondaries.csv
  std::mt19937 rng(42);
  std::shuffle(inputLines.begin(), inputLines.end(), rng);

  int count = 0;
  for (const std::string& line : inputLines) {
    std::stringstream ss(line);
    std::string val;
    double x_mm, y_mm, z_mm, t_ps, e_eV;

    std::getline(ss, val, ','); x_mm = std::stod(val);
    std::getline(ss, val, ','); y_mm = std::stod(val);
    std::getline(ss, val, ','); z_mm = std::stod(val);
    std::getline(ss, val, ','); t_ps = std::stod(val);
    std::getline(ss, val, ','); e_eV = std::stod(val);

    // Convert mm -> cm and ps -> ns for Garfield++
    const double x_cm = x_mm * 0.1;
    const double y_cm = y_mm * 0.1;
    const double z_cm = z_mm * 0.1;
    const double t_ns = t_ps * 1e-3;

    // Track this electron until its energy drops below excitation threshold (~10 eV)
    g_current_time_ns = t_ns;

    aval.SetTimeWindow(t_ns, t_ns + 0.02);
    aval.AvalancheElectron(x_cm, y_cm, z_cm, t_ns, e_eV, 0., 0., 0.);
    ++count;
  }

  std::cout << "Simulated " << count << " secondary electrons.\n";
  return 0;
}
