# 4. Maximum power transfer

A small load on a source draws much current at little voltage, a large one much voltage at little current; in between lies the load that takes the most power. With the equivalent of [page 3](03-equivalents.md) its value is known in advance. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S08 — The load that takes the most power equals the Thevenin resistance

**Statement.** A load $R_L$ on a port with $V_\text{th} \ne 0$ and $R_\text{th} > 0$ takes the power

$$P = \frac{V_\text{th}^2\,R_L}{(R_\text{th} + R_L)^2},$$

which is largest at $R_L = R_\text{th}$, where it is $V_\text{th}^2 / 4R_\text{th}$.

![Power taken by a load in the middle of the bridge](figures/load-power.svg)

*Figure: power taken by a load in the middle of the Wheatstone bridge of S01, from `load_power` with the whole bridge (dots) and from the formula (line); the dashed line marks $R_\text{th} = 425/3$ Ω.*

**Assumptions and where they break.** Those of S06, with a load that can be chosen freely while the source stays as it is. In the other direction, for a given load, the best internal resistance of the source is zero. With alternating current the load has to be the complex conjugate of the source impedance.

**Derivation outline.** Insert $i = V_\text{th} / (R_\text{th} + R_L)$ in $P = R_L\,i^2$. The derivative with respect to $R_L$ is $V_\text{th}^2 (R_\text{th} - R_L) / (R_\text{th} + R_L)^3$, positive below $R_\text{th}$ and negative above it. Fiore, *DC Electrical Circuit Analysis* (version 1.0.14), section 6.6.

**Code.** `load_power` in `src/power.c` solves the network with the load; `peak_load` sweeps the load over twelve decades and narrows the interval around the best one. Neither uses the equivalent.

**Check.** `test_peak_at_rth`: for 200 random networks of 3 to 40 nodes and a random port with $\lvert V_\text{th} \rvert > 0.1$ V the peak of the sweep lies within 0.1 % of the $R_\text{th}$ of `thevenin_equivalent` and its height within $10^{-6}$ of $V_\text{th}^2 / 4R_\text{th}$. `test_no_load_takes_more`: 20 other loads on each of 200 ports take no more than that, to $10^{-8}$. Measured: the load within $6.8 \times 10^{-7}$, the height within $4.0 \times 10^{-13}$, no other load above it.

## S09 — The curve around the peak, and its efficiency

**Statement.** With $x = R_L / R_\text{th}$,

$$\frac{P}{P_\text{max}} = \frac{4x}{(1 + x)^2},$$

the same for $x$ and $1/x$. A source $E$ with internal resistance $R_\text{th}$ delivers to the load the fraction

$$\eta = \frac{x}{1 + x}$$

of its power: only half at the peak.

![Power and efficiency against the load](figures/power-curve.svg)

*Figure: power over its maximum (blue) and efficiency (orange) against the load for a source of 10 V with 50 Ω, from `load_power` and `mna_solve` (dots) and the formulas (lines).*

**Assumptions and where they break.** The efficiency holds for a real source with one internal resistance. The equivalent of a larger network does not have the inner losses of that network (S06), so there $\eta$ is only an upper bound for a network with a single source.

**Derivation outline.** Divide the power of S08 by its maximum. The source delivers $E\,i = (R_\text{th} + R_L)\,i^2$, of which $R_L\,i^2$ reaches the load. Because the curve is flat at the top, a load wrong by a factor of 2 still takes $8/9$ of the maximum. Fiore, section 6.6, plots the same symmetrical curve and notes the efficiency of 50 %.

**Code.** `load_power` in `src/power.c`.

**Check.** `test_power_curve`: for 1000 random sources and loads with $x$ from 0.01 to 100 the power, its symmetry and the efficiency agree with the formulas within $10^{-12}$. `test_power_refuses`: a load that is not a positive finite resistance, a missing node, an ideal source and a network without a source are refused. Measured: power within $8.4 \times 10^{-16}$, efficiency within $1.2 \times 10^{-14}$.
