import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

df337 = pd.read_csv("glow_337.csv")
df391 = pd.read_csv("glow_391.csv")

# ZWO ASI120MM mini (3.75 µm)
y_bin_size = 0.5 # mm
z_bin_size = 5.0 # mm

z_center = df337["z_mm"].median()

print(df337["z_mm"].min(), df337["z_mm"].max())


# Camera field of view: 10 mm x 10 mm at native pixel resolution.
y_bins = np.arange(-5, 5 + y_bin_size, y_bin_size)
z_bins = np.arange(z_center - 900,
                   z_center + 790 + z_bin_size,
                   z_bin_size)

print(z_bins[0], z_bins[-1])

img_337, _, _ = np.histogram2d(df337["y_mm"], df337["z_mm"], bins=[y_bins, z_bins])
img_391, _, _ = np.histogram2d(df391["y_mm"], df391["z_mm"], bins=[y_bins, z_bins])

# Use all recorded z positions for the transverse profiles. Coarser y bins
# make the profiles readable while the camera image above stays at pixel size.
profile_bin_width = 0.5 # mm
profile_bins = np.arange(-5, 5 + profile_bin_width, profile_bin_width)
y_centers = (profile_bins[:-1] + profile_bins[1:]) / 2
prof337, _ = np.histogram(df337["y_mm"], bins=profile_bins)
prof391, _ = np.histogram(df391["y_mm"], bins=profile_bins)

# Normalize profiles to peak = 1.0
norm337 = prof337 / max(np.max(prof337), 1)
norm391 = prof391 / max(np.max(prof391), 1)
true_beam = np.exp(-0.5 * (y_centers / 1.0)**2) # True 1mm Gaussian beam 

# Mask out noisy outer edges where 391 nm counts are tiny.
mask = prof391 > (0.05 * np.max(prof391))
ratio = np.full_like(prof337, np.nan, dtype=float)
ratio[mask] = norm337[mask] / norm391[mask]  # 337/391 ratio

fig, axes = plt.subplots(1, 3, figsize=(15, 4.5))

im = axes[0].imshow(img_337, aspect ="auto", origin="lower",
                    extent=[z_bins[0], z_bins[-1], y_bins[0], y_bins[-1]], cmap="viridis")
axes[0].set_title("Simulated side Camera (337 nm)")
axes[0].set_xlabel("Beam Axis z (mm)")
axes[0].set_ylabel("Transverse Position y (mm)")
plt.colorbar(im, ax=axes[0], label="Photon Counts")

axes[1].plot(y_centers, true_beam, "k--", label="True Beam (1 mm Gaussian)")
axes[1].plot(y_centers, norm391, label="391 nm Glow", lw=2)
axes[1].plot(y_centers, norm337, label="337 nm Glow", lw=2)
axes[1].set_title("Normalized Transverse Beam Shape")
axes[1].set_xlabel("Transverse Position y (mm)")
axes[1].set_ylabel("Normalized Brightness")
axes[1].legend()
axes[1].grid(True, alpha=0.3)

axes[2].plot(y_centers, ratio, color="purple", lw=2.5)
axes[2].axhline(1.0, color="gray", linestyle="--")
axes[2].set_title("337 nm / 391 nm Ratio Across Beam")
axes[2].set_xlabel("Transverse Position (mm)")
axes[2].set_ylabel("Normalized Ratio")
axes[2].grid(True, alpha=0.3)

plt.tight_layout()
plt.show()

