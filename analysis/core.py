import numpy as np
import matplotlib.pyplot as plt

for filename in ("glow_337.csv", "glow_391.csv"):
  points = np.loadtxt(filename, delimiter=",", skiprows=1)

  if points.size == 0:
    print(f"{filename}: no data rows")
    continue

  x, y, z = points.reshape(-1, 3).T

  fig, axes = plt.subplots(1, 2, figsize=(13, 7))

  # Zoomed transverse view of the beam core
  core_range = [[-10, 10], [-10, 10]]
  axes[0].hist2d(x, y, bins=30, range=core_range)
  axes[0].set(xlabel="x (mm)", ylabel="y (mm)", title="Cross-section (±10 mm)")
  axes[0].set_aspect("equal", adjustable="box")

  axes[1].scatter(x, y, s=8)
  axes[1].set(xlabel="x (mm)", ylabel="y (mm)", title="Core scatter (±50 mm)")
  axes[1].set_xlim(-50, 50)
  axes[1].set_ylim(-50, 50)
  axes[1].set_aspect("equal", adjustable="box")
  
  fig.suptitle(filename)
  fig.tight_layout()
  plt.show()
