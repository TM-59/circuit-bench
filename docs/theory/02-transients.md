# 2. RC and RL transients

A capacitor holds its voltage and an inductor its current; when a source is switched on, both follow it with a delay. With one of them in a resistive circuit the delay is a single exponential, the best known waveform of electronics. The simulation turns every capacitor and inductor into a resistor and a current source for the length of one time step, so that the solver of [page 1](01-nodal-analysis.md) computes the whole waveform. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S04 — One exponential with time constant RC or L/R

**Statement.** After a voltage $E$ is applied to a resistor $R$ in series with a capacitor $C$ or an inductor $L$,

$$v_C(t) = E + (v_0 - E)\,e^{-t/\tau}, \quad \tau = RC, \qquad i_L(t) = \frac{E}{R} + \Bigl(i_0 - \frac{E}{R}\Bigr)\,e^{-t/\tau}, \quad \tau = \frac{L}{R}.$$

From $v_0 = 0$ this is $v_C = E\,(1 - e^{-t/\tau})$. In any circuit of resistors and constant sources with one capacitor, $R$ is the resistance seen from the capacitor with the sources set to zero.

![Capacitor voltage and inductor current after a step](figures/transient.svg)

*Figure: capacitor voltage ($R = 1$ kΩ, $C = 1$ µF) charging from 0 V and discharging from 1 V, and the current of an inductor ($R = 1$ kΩ, $L = 0.5$ H) after 0.6 V is applied, from `transient_run` (dots, every 125th of 2000 steps) and the exponentials (lines).*

**Assumptions and where they break.** Ideal linear elements: no leakage, no series resistance in the capacitor, no saturation or winding resistance in the inductor. The source switches instantly. With two or more energy stores the response is a sum of exponentials, or of damped oscillations; the simulation covers those too, this statement does not.

**Derivation outline.** Kirchhoff's laws give $R\,C\,\dot v_C + v_C = E$ and $L\,\dot\imath_L + R\,i_L = E$, linear equations of first order whose solutions decay to the constant one with $e^{-t/\tau}$. The charging curve and $\tau = RC$, and $L/R$ for the inductor, are in Fiore, *DC Electrical Circuit Analysis* (version 1.0.14), sections 8.4 and 9.5. For a larger circuit, replacing everything but the capacitor by its equivalent source (S06) leaves the same equation.

**Code.** `transient_run` in `src/transient.c`.

**Check.** `test_rc_exponential` and `test_rl_exponential`: for 200 random circuits each ($R$ over four decades, $\tau$ over many more, random source and initial value) the simulated waveform is within $1 \times 10^{-6}$ of the exponential at all 2001 times of five time constants, relative to the sum of its initial and final size. `test_rc_network`: the same for 200 capacitors behind a loaded divider, with $\tau = (R_3 + R_1 \parallel R_2)\,C$. Measured: within $1.9 \times 10^{-7}$ in all three.

## S05 — The trapezoidal rule: error $(h/\tau)^2 / 12e$

**Statement.** Over a step $h$ the trapezoidal rule replaces a capacitor by a resistor $h / 2C$ in parallel with a current source, and an inductor by a resistor $2L / h$ with one:

$$i_{n+1} = \frac{2C}{h}\,v_{n+1} - \Bigl(\frac{2C}{h}\,v_n + i_n\Bigr), \qquad i_{n+1} = \frac{h}{2L}\,v_{n+1} + \Bigl(i_n + \frac{h}{2L}\,v_n\Bigr).$$

For the exponential of S04 the largest error, relative to the step from initial to final value, is

$$\frac{1}{12\,e} \Bigl(\frac{h}{\tau}\Bigr)^2$$

to leading order, at $t = \tau$; halving the step divides it by four.

![Error of the trapezoidal rule against the step](figures/trapezoidal.svg)

*Figure: largest error while a capacitor charges over five time constants against the step, on logarithmic axes, from `transient_run` (dots) and the formula (line).*

**Assumptions and where they break.** A waveform that is smooth within every step. The first step after a jump needs the current just after the jump, which the code gets by solving the circuit with capacitors as voltage sources and inductors as current sources. A step longer than $2\tau$ makes the simulated value overshoot and ring, although it still settles; the rule does not damp such ringing.

**Derivation outline.** Integrating $C \dot v = i$ over a step with the mean of the end values gives the first formula, $L\,\dot\imath = v$ the second. For $\dot y = -y/\tau$ every step multiplies by $\dfrac{1 - h/2\tau}{1 + h/2\tau} = \exp\bigl(-h/\tau - (h/\tau)^3/12 - \cdots\bigr)$, so after the time $t$ the simulated exponential has decayed too far by the factor $1 - \tfrac{1}{12} (h/\tau)^2\,t/\tau$. The error $\tfrac{1}{12}(h/\tau)^2\,(t/\tau)\,e^{-t/\tau}$ is largest at $t = \tau$.

**Code.** `transient_run` in `src/transient.c` builds the companion circuit of every step and calls `mna_solve`.

**Check.** `test_trapezoidal_order`: for $h$ from $\tau/20$ to $\tau/640$, halved each time, the measured order is within 0.02 of 2 and, from $\tau/40$ on, the error is within 1 % of the formula. `test_transient_refuses`: nine bad inputs are refused, among them a capacitor in parallel with a voltage source. Measured: order within 0.0003 of 2 and error within 0.007 % of the formula.
