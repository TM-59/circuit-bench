# 5. The Sallen–Key low-pass filter

Two resistors, two capacitors and an op-amp make a low-pass filter whose edge can be sharper than that of any circuit of resistors and capacitors alone. It is solved here as a circuit, with phasors in place of voltages, and compared with its formulas. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

The circuit: the input drives $R_1$, then $R_2$, then the non-inverting input of the op-amp; $C_1$ goes from that input to ground, and $C_2$ from the node between the resistors to the output. Two more resistors set the gain $K \ge 1$ from the non-inverting input to the output ($K = 1$: the output is wired to the inverting input).

## S10 — The transfer function

**Statement.** In the steady state at the frequency $f$ the output is $H$ times the input, with

$$H = \frac{K}{1 - x^2 + j\,x/Q}, \qquad x = \frac{f}{f_c},$$

where $f_c$ and $Q$ depend on the parts (S11). Far below $f_c$ the gain is $K$; far above it, it falls as $K/x^2$, 40 dB per decade.

![Gain of three Sallen-Key filters against frequency](figures/sallen-key.svg)

*Figure: gain of three filters with $K = 1$ and $f_c = 1$ kHz, $Q = 0.5$, $1/\sqrt 2$ and 3, from `sallen_key_response`, which solves the circuit (dots), and from the formula (lines).*

**Assumptions and where they break.** The op-amp is ideal: infinite gain, no input current, no output resistance. A real one loses gain with frequency; its output resistance also lets the input through $C_2$ to the output, so that the gain stops falling and rises again far above $f_c$.

**Derivation outline.** At one frequency a capacitor is an admittance $j\omega C$ and an inductor $1/j\omega L$, so the equations of S01 hold with complex numbers. An ideal op-amp adds one unknown, its output current, and one equation, equal voltages at its inputs. For this circuit elimination gives $H = K / (s^2 R_1 R_2 C_1 C_2 + s\,(R_1 C_1 + R_2 C_1 + R_1 C_2 (1 - K)) + 1)$ with $s = j\omega$. Karki, *Analysis of the Sallen-Key Architecture*, Texas Instruments application report SLOA024B, sections 2 and 3.

**Code.** `ac_solve` in `src/ac.c` solves any circuit of resistors, capacitors, inductors, sources and ideal op-amps; `sallen_key_response` in `src/filter.c` builds this one.

**Check.** `test_transfer_function`: for 1000 random filters with $Q$ from 0.2 to 20 and one frequency each, $x$ from 0.01 to 100, $H$ of the solved circuit and the formula differ by at most $10^{-9}$ relative, as complex numbers. Measured: $4.3 \times 10^{-13}$. `test_ac_refuses`: an RC divider at its corner has the gain $1/\sqrt 2$ and the phase $-45°$; bad frequencies, values, nodes and circuits are refused.

## S11 — Cutoff frequency and quality from the parts

**Statement.**

$$f_c = \frac{1}{2\pi\sqrt{R_1 R_2 C_1 C_2}}, \qquad Q = \frac{\sqrt{R_1 R_2 C_1 C_2}}{R_1 C_1 + R_2 C_1 + R_1 C_2\,(1 - K)}.$$

At $f_c$ the output lags the input by exactly 90° and the gain is $KQ$. For $Q = 1/\sqrt 2$ (Butterworth) the gain is $K/\sqrt{1 + x^4}$, 3 dB down at $f_c$.

![Phase of three Sallen-Key filters against frequency](figures/sallen-key-phase.svg)

*Figure: phase of the three filters above, from `sallen_key_response` (dots) and from the formula (lines). All pass −90° at $f_c$; the higher $Q$, the steeper.*

**Assumptions and where they break.** The denominator of $Q$ is positive. At zero the filter becomes an oscillator, and beyond it is unstable: a steady state exists in the formulas but never sets in. Except for $Q = 1/\sqrt 2$ the cutoff $f_c$ is not the point 3 dB down.

**Derivation outline.** Compare the denominator of $H$ with $1 - x^2 + jx/Q$. At $x = 1$ only the imaginary part is left, $H = -jKQ$. For $Q^2 = 1/2$, $\lvert 1 - x^2 + jx/Q \rvert^2 = 1 + x^4$. Karki, sections 2 and 3.

**Code.** `sallen_key_design` in `src/filter.c` has the formulas; `sallen_key_measure` reads $f_c$ and $Q$ off the response of the circuit instead, by bisection on the phase and from the gain there.

**Check.** `test_cutoff_and_q`: for 1000 random filters the measured $f_c$ and $Q$ agree with the formulas within $10^{-9}$ relative. Measured: $3.8 \times 10^{-15}$ and $1.2 \times 10^{-11}$. `test_butterworth`: with $R_1 = R_2$, $C_2 = 2C_1$ and $K = 1$ the gain follows $1/\sqrt{1 + x^4}$ within $10^{-9}$ for $x$ from 0.01 to 100.
