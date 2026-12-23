import numpy as np
from pathlib import Path


def load_points_c_array(filename):
    """
    Load points from a C-style array of {x, y, z} entries.
    """
    text = Path(filename).read_text()

    # Remove braces and semicolons
    for ch in "{};":
        text = text.replace(ch, " ")

    # Split on commas
    tokens = text.split(",")

    # Convert to floats
    values = [float(tok.strip()) for tok in tokens if tok.strip()]

    if len(values) % 3 != 0:
        raise ValueError("Number of values is not a multiple of 3")

    points = np.array(values, dtype=float).reshape(-1, 3)
    return points


def estimate_cone_slope(points, percentile=90, nbins=40):
    """
    Estimate cone slope assuming:
    - z axis is cone axis
    - x=y=0 is cone centerline
    """

    x, y, z = points.T

    # Radius from cone axis
    r = np.sqrt(x**2 + y**2)
    h = z

    # Slice along height
    bins = np.linspace(h.min(), h.max(), nbins + 1)

    h_fit = []
    r_fit = []

    for i in range(nbins):
        mask = (h >= bins[i]) & (h < bins[i + 1])
        if mask.sum() >= 5:
            h_fit.append(0.5 * (bins[i] + bins[i + 1]))
            r_fit.append(np.percentile(r[mask], percentile))

    if len(h_fit) < 2:
        raise RuntimeError("Not enough data to fit a cone")

    h_fit = np.array(h_fit)
    r_fit = np.array(r_fit)

    # Linear regression: r = a*h + b
    a, b = np.polyfit(h_fit, r_fit, 1)

    # Cone half-angle
    theta_rad = np.arctan(abs(a))
    theta_deg = np.degrees(theta_rad)

    return a, b, theta_deg


if __name__ == "__main__":
    import sys

    if len(sys.argv) < 2:
        print("Usage: python cone_slope.py leds.txt")
        sys.exit(1)

    points = load_points_c_array(sys.argv[1])

    slope, intercept, angle = estimate_cone_slope(points)

    print(f"Number of LEDs: {len(points)}")
    print(f"Slope dr/dh: {slope:.6f}")
    print(f"Cone half-angle: {angle:.2f} degrees")
    print(f"Full cone angle: {2 * angle:.2f} degrees")
