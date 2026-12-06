# Group 7 Task 2

- Histogram export `--histogram` saves the selected channel, all channels, or average intensity.
- H4 `--hpower` applies the power 2/3 histogram transformation.
- C1 `--cmean` and `--cvariance` calculate mean and variance.
- C2 `--cstdev` and `--cvarcoi` calculate standard deviation and variation coefficient I.
- C3 `--casyco` calculates the asymmetry coefficient.
- C4 `--cflaco` calculates the flattening coefficient (excess kurtosis).
- C5 `--cvarcoii` calculates variation coefficient II.
- C6 `--centropy` calculates information source entropy.
- S3 `--sexdeti` extracts details with the N, NE, E, and SE masks. The N mask also has an optimized implementation.
- O2 `--orobertsii` applies the Roberts II edge operator.

# Group 7 Task 3

- `--morph` applies binary dilation, erosion, opening, closing, or hit-or-miss.
- M3 `--m3` extracts the binary component reachable from a chosen point and reports the fixed-point iteration.
- R1 `--grow` segments a grayscale image from one or more seeds using fixed-seed, adjacent-pixel, or running-mean criteria. It supports four or eight neighbors, optional region merging, and exact label export.

# Group 7 Task 4

- `--transform` runs a direct discrete Fourier transform or a fast Fourier transform (T1), saves the spectrum, and reconstructs the image.
- `--filter` applies low-pass (F1), high-pass (F2), band-pass (F3), band-stop (F4), or directional high-pass filtering (F5), or shifts the image using Fourier phase (F6).
- `--benchmark` compares forward and inverse transform timings and reconstruction errors.
