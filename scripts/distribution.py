import numpy as np
import matplotlib.pyplot as plt

for filename in ("glow_337.csv", "glow_391.csv"):
  points = np.loadtxt(filename, delimiter=",", skiprows=1)

  if points.size == 0:
    print(f"{filename}: no data rows")
    continue

  x, y, z = points.reshape(-1, 3).T

  fig, axes = plt.subplots(2, 3, figsize=(13, 7))

  # Longitudinal view, full range
  axes[0, 0].hist2d(z, y, bins=15)
  axes[0, 0].set(xlabel="z (mm)", ylabel="y (mm)", title="Side view (full range)")

  axes[1, 0].scatter(z, y, s=8)
  axes[1, 0].set(xlabel="z (mm)", ylabel="y (mm)", title="Side view scatter")

  # Transverse view, full range
  axes[0, 1].hist2d(x, y, bins=15)
  axes[0, 1].set(xlabel="x (mm)", ylabel="y (mm)", title="Cross-section (full range)")

  axes[1, 1].scatter(x, y, s=8)
  axes[1, 1].set(xlabel="x (mm)", ylabel="y (mm)", title="Cross-section scatter")

  # Zoomed transverse view of the beam core
  core_range = [[-50, 50], [-50, 50]]
  axes[0, 2].hist2d(x, y, bins=30, range=core_range)
  axes[0, 2].set(xlabel="x (mm)", ylabel="y (mm)", title="Cross-section (±50 mm)")

  axes[1, 2].scatter(x, y, s=8)
  axes[1, 2].set(xlabel="x (mm)", ylabel="y (mm)", title="Core scatter (±50 mm)")
  axes[1, 2].set_xlim(-50, 50)
  axes[1, 2].set_ylim(-50, 50)

  for ax in (axes[0, 1], axes[1, 1], axes[0, 2], axes[1, 2]):
    ax.set_aspect("equal", adjustable="box")
  
  fig.suptitle(filename)
  fig.tight_layout()
  plt.show()
