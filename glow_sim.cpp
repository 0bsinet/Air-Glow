#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <string>

#include "Garfield/MediumMagboltz.hh"
#include "Garfield/ComponentUser.hh"
#include "Garfield/Sensor.hh"
#include "Garfield/AvalancheMicroscopic.hh"

using namespace Garfield;

// CLEAR Bunch Parameters
const double Q_bunch = 1.0e-9;      // Total charge (1.0 nC)
const double sigma_r = 0.1;         // Beam width (cm)
const double sigma_t = 1.0e-3;      // Pulse duration (ns) 
const double c_cm_ns = 29.9792;     // Speed of light (cm/ns)
const double z_start = -50.0;       // Beam starting position (cm)
const double eps0_V_cm = 8.854e-14; // Permittivity of free space ( C / (V * cm))

// Global clock updated at every microscopic step
double g_current_time_ns = 0.0;

// CSV files for UV photon emission coordinates
std::ofstream out337("glow_337.csv"); // lambda = 337 nm
std::ofstream out391("glow_391.csv"); // lambda = 391 nm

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

  // Spatially centered bunch field; ComponentUser supplies no time argument.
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

// Callback triggered on every electron-molecule collision
void handleInelastic(double x, double y, double z, double t,
                     int type, int level, Medium*) {
  // Magboltz level excitation energies (eV) for N2 states:
  // ~11.03 eV threshold -> emits 337 nm
  // ~18.75 eV threshold -> emits 391 nm
  if (level >= 15 && level <= 22) {
    out337 << x * 10.0 << "," << y * 10.0 << "," << z * 10.0 << "\n"; // convert cm -> mm
  } else if (level >= 28 && level <= 35) {
    out391 << x * 10.0 << "," << y * 10.0 << "," << z * 10.0 << "\n"; 
  }
}

int main() {
  out337 << "x_mm,y_mm,z_mm\n";
  out391 << "x_mm,y_mm,z_mm\n";

  // Atmospheric air at 1 atm
  MediumMagboltz gas;
  gas.SetComposition("n2", 78.0, "o2", 21.0, "ar", 1.0);
  gas.SetTemperature(293.15);
  gas.SetPressure(760.0);
  gas.Initialise(true);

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
  aval.SetUserHandleInelastic(handleInelastic);

  // Read secondary electrons from Geant4's CSV file
  std::ifstream infile("secondaries.csv");
  std::string line;
  std::getline(infile, line);

  aval.SetUserHandleStep(handleStep);

  int count = 0;
  while (std::getline(infile, line) && count < 10000) {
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
    aval.AvalancheElectron(x_cm, y_cm, z_cm, t_ns, e_eV, 0., 0., 0.);
    ++count;
  }

  std::cout << "Simulated " << count << " secondary electrons.\n";
  return 0;
}
