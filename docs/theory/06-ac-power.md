# 6. AC power and the power factor

With alternating voltage the power taken by a load changes at every moment, and part of it only flows back and forth. Phasors give the averages without following the waveform; here they are compared with averages over simulated waveforms. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S12 — Real, reactive and apparent power

**Statement.** A load has the voltage $v = \hat V \cos \omega t$ and takes the current $i = \hat I \cos(\omega t - \theta)$ in the steady state. With the rms values $V = \hat V/\sqrt 2$ and $I = \hat I/\sqrt 2$ the apparent power is $S = V I$, and

$$P = \overline{v\,i} = S\cos\theta, \qquad Q = S\sin\theta, \qquad S^2 = P^2 + Q^2.$$

The power factor is $P/S = \cos\theta$. In phasors $P + jQ = \tfrac12 \underline{V}\,\underline{I}^*$.

![Voltage, current and power of an inductive load over two periods](figures/ac-power.svg)

*Figure: voltage, current and power of 100 Ω in series with 100 Ω of inductive reactance at 1 V amplitude, two periods in the steady state: `transient_run` (dots) and the phasors of `ac_solve` (lines). The power is negative while the inductor returns energy; its average is the black line, from `ac_power`.*

**Assumptions and where they break.** Everything is linear and driven at one frequency for long enough that the start has died away. The current of a rectifier is not a sine: then $P/S$ is smaller than the cosine of any angle in this picture, because the harmonics add to $I$ but not to $P$.

**Derivation outline.** $\cos a \cos b = \tfrac12[\cos(a - b) + \cos(a + b)]$ gives $v\,i = S\,[\cos\theta + \cos(2\omega t - \theta)]$; the second term averages to zero over a period. Delaying $v$ by a quarter period turns the first term into $\sin\theta$, which is how $Q$ is measured on a waveform. Fiore, *AC Electrical Circuit Analysis* (version 1.1.13), chapter 7.

**Code.** `ac_power` in `src/ac_power.c` from the phasors of `ac_solve` in `src/ac.c`.

**Check.** `test_time_averages`: 160 random loads of four kinds (R–L, R–C, R in series with R ∥ L, R–L parallel to R–C) are simulated by `transient_run` with 400 steps per period; after 100 periods the averages over one period and the phasor results for $P$, $Q$, $S$ and the power factor agree within 0.1 % of $S$. Measured: 0.0023 %. `test_textbook_example`: example 7.4 of Fiore is reproduced within 0.5 %, the rounding of its three printed digits.

## S13 — Correcting the power factor with a capacitor

**Statement.** A load that takes $P$ and $Q > 0$ at the rms voltage $V$ gets the power factor $\cos\theta'$ from a capacitor

$$C = \frac{Q - P\tan\theta'}{\omega V^2}$$

in parallel with it. $P$ does not change, and the source current falls by the factor $\cos\theta / \cos\theta'$. The current is smallest at the power factor 1, $C = Q/\omega V^2$.

![Source current and power factor against the parallel capacitor](figures/power-factor.svg)

*Figure: source current over its value without a capacitor (blue) and power factor (orange) for a load with $\cos\theta = 0.6$, against the capacitor in units of $Q/\omega V^2$: `ac_solve` (dots) and the formulas (lines).*

**Assumptions and where they break.** The source holds its voltage whatever the current. Behind the inductance of a real line the capacitor also raises the voltage and forms a resonant circuit with the line. A capacitor beyond $Q/\omega V^2$ makes the current lead, and it rises again.

**Derivation outline.** A capacitor at the voltage $V$ takes $-\omega C V^2$ of reactive power and no real power. Reactive powers add, so $Q - \omega C V^2 = P\tan\theta'$. With $P = V I \cos\theta$ unchanged, $I \propto 1/\cos\theta$. Fiore, chapter 7, *Power Factor Correction*: add a reactive power of the opposite sign.

**Code.** `correction_capacitor` in `src/ac_power.c`.

**Check.** `test_correction`: for 200 random R–L loads at 50 or 60 Hz and random targets the solved circuit has the target power factor, the same $P$ and the predicted current within $10^{-9}$; for 50 loads corrected to 1, a capacitor 1 % larger or smaller gives more current. Measured: within $4.5 \times 10^{-16}$. `test_correction_refuses`: bad arguments and targets that need no capacitor are refused.
