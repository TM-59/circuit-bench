# Theory handbook

Why the models are correct, from the repository alone: every law and formula the code relies on, each stated in Markdown **with a figure**, its assumptions, a derivation outline or a reference, the place in the code that implements it, and the test that checks it numerically within a stated tolerance.

- Conventions: SI units; node 0 is ground ($v_0 = 0$); every element has two terminals $a$ and $b$, and its current $i$ is counted from $a$ through the element to $b$, so its voltage $v_a - v_b$ and its current follow the passive sign convention (an element with $(v_a - v_b)\,i < 0$ delivers power). A voltage source of value $E$ holds $v_a - v_b = E$; a current source of value $J$ drives $i = J$ from $a$ through itself to $b$.
- The reference values are solved by hand (series and parallel reduction, a Thevenin equivalent, the voltage halving of a ladder) and written out in the tests independently of `src/circuit.c`.
- Figures and the numbers quoted in the text are produced by the code itself: `make theory-figs` rewrites [figures/](figures/) and [figures/values.md](figures/values.md).
- `make theory-check` fails when a statement has no figure, a link or figure is broken, a legend covers data, a referenced function or test no longer exists, or a public function is missing from the tables below.

## Pages

1. [Modified nodal analysis](01-nodal-analysis.md) — Kirchhoff's laws as one linear system, hand-solved networks, the R–2R ladder, and when the system has a unique solution
2. [RC and RL transients](02-transients.md) — the exponential with time constant $RC$ or $L/R$, and the error of the trapezoidal rule
3. [Thevenin and Norton equivalents](03-equivalents.md) — any network seen from two nodes as one source and one resistance
4. [Maximum power transfer](04-maximum-power.md) — the load that takes the most power, the curve around it and the efficiency
5. [The Sallen–Key low-pass filter](05-sallen-key.md) — phasors and op-amps in the nodal equations, the transfer function, cutoff frequency and quality
6. [AC power and the power factor](06-ac-power.md) — real, reactive and apparent power from phasors, and the capacitor that corrects the power factor

## How the pieces depend on each other

```mermaid
flowchart TD
    S01["S01 KCL + KVL + Ohm as one linear system: hand-solved networks"] --> S02["S02 R-2R ladder: v_k = E / 2^(k-1)"]
    S01 --> S03["S03 unique exactly when every node reaches ground and no voltage sources form a loop; KCL and power balance hold"]
    S01 --> S04["S04 RC and RL: one exponential with tau = RC or L/R"]
    S04 --> S05["S05 trapezoidal rule: largest error (h/tau)^2 / 12e"]
    S03 --> S06["S06 Thevenin: i = Vth / (Rth + RL) for every load"]
    S06 --> S07["S07 Norton: Vth = Rth In"]
    S06 --> S04
    S06 --> S08["S08 maximum power at RL = Rth: Vth^2 / 4 Rth"]
    S08 --> S09["S09 power curve 4x / (1+x)^2, efficiency x / (1+x)"]
    S01 --> S10["S10 Sallen-Key: H = K / (1 - x^2 + jx/Q)"]
    S10 --> S11["S11 fc = 1 / 2 pi sqrt(R1 R2 C1 C2), H(fc) = -jKQ"]
    S10 --> S12["S12 P = S cos(theta), Q = S sin(theta)"]
    S12 --> S13["S13 power factor correction: C = (Q - P tan) / omega V^2"]
```

## Coverage: statement → page → figure → code → test

| ID | Statement | Page | Figure | Code | Test |
|---|---|---|---|---|---|
| S01 | Kirchhoff's current law at every node, Kirchhoff's voltage law through the node voltages and Ohm's law form the linear system $\begin{bmatrix} G & B \\ B^\mathsf{T} & 0 \end{bmatrix} \begin{bmatrix} v \\ j \end{bmatrix} = \begin{bmatrix} s \\ e \end{bmatrix}$; its solution gives the node voltages and source currents found by hand for a divider, a current-driven network, an unbalanced Wheatstone bridge and a floating voltage source | [1](01-nodal-analysis.md) | `figures/bridge.svg` | `src/circuit.c#mna_solve` | `tests/test_circuit.c#test_hand_solved_networks` |
| S02 | In an R–2R ladder driven by $E$ the node voltages halve at every step, $v_k = E / 2^{k-1}$, and the source current is $E / R$ | [1](01-nodal-analysis.md) | `figures/ladder.svg` | `src/circuit.c#mna_solve` | `tests/test_circuit.c#test_r2r_ladder` |
| S03 | The system has a unique solution exactly when every node is joined to ground by resistors and voltage sources and the voltage sources form no loop; the solution then satisfies Kirchhoff's current law at every node and Tellegen's power balance $\sum_k (v_{a_k} - v_{b_k})\, i_k = 0$ | [1](01-nodal-analysis.md) | `figures/balance.svg` | `src/circuit.c#mna_solve` | `tests/test_circuit.c#test_kcl_and_power_balance`, `tests/test_circuit.c#test_rejects_singular_circuits` |
| S04 | $v_C = E + (v_0 - E)\,e^{-t/RC}$ and $i_L = E/R + (i_0 - E/R)\,e^{-tR/L}$; with one capacitor in a resistive circuit $R$ is the resistance it sees | [2](02-transients.md) | `figures/transient.svg` | `src/transient.c#transient_run` | `tests/test_transient.c#test_rc_exponential`, `tests/test_transient.c#test_rl_exponential`, `tests/test_transient.c#test_rc_network` |
| S05 | The trapezoidal rule turns a capacitor into a resistor $h/2C$ and an inductor into a resistor $2L/h$, each with a current source; its largest error on the exponential is $(h/\tau)^2 / 12e$ | [2](02-transients.md) | `figures/trapezoidal.svg` | `src/transient.c#transient_run` | `tests/test_transient.c#test_trapezoidal_order` |
| S06 | Between two nodes a circuit with a unique solution acts on every load like the open-circuit voltage $V_\text{th}$ in series with the resistance $R_\text{th}$ left when all sources are zero: $i = V_\text{th} / (R_\text{th} + R_L)$ | [3](03-equivalents.md) | `figures/thevenin.svg` | `src/equivalent.c#thevenin_equivalent` | `tests/test_equivalent.c#test_ports_by_hand`, `tests/test_equivalent.c#test_load_current` |
| S07 | For $R_\text{th} > 0$ it also acts like the short-circuit current $I_\text{n}$ in parallel with $R_\text{th}$, and $V_\text{th} = R_\text{th} I_\text{n}$ | [3](03-equivalents.md) | `figures/norton.svg` | `src/equivalent.c#norton_equivalent` | `tests/test_equivalent.c#test_ports_by_hand`, `tests/test_equivalent.c#test_norton` |
| S08 | A load takes $P = V_\text{th}^2 R_L / (R_\text{th} + R_L)^2$, largest at $R_L = R_\text{th}$ with $V_\text{th}^2 / 4R_\text{th}$ | [4](04-maximum-power.md) | `figures/load-power.svg` | `src/power.c#load_power`, `src/power.c#peak_load` | `tests/test_power.c#test_peak_at_rth`, `tests/test_power.c#test_no_load_takes_more` |
| S09 | With $x = R_L / R_\text{th}$ the power is $4x / (1 + x)^2$ of its maximum, equal for $x$ and $1/x$, and the efficiency of the source $x / (1 + x)$ | [4](04-maximum-power.md) | `figures/power-curve.svg` | `src/power.c#load_power` | `tests/test_power.c#test_power_curve` |
| S10 | In the steady state the Sallen–Key low-pass has $H = K / (1 - x^2 + jx/Q)$ with $x = f/f_c$ | [5](05-sallen-key.md) | `figures/sallen-key.svg` | `src/ac.c#ac_solve`, `src/filter.c#sallen_key_response` | `tests/test_filter.c#test_transfer_function`, `tests/test_filter.c#test_ac_refuses` |
| S11 | $f_c = 1 / 2\pi\sqrt{R_1 R_2 C_1 C_2}$ and $Q = \sqrt{R_1 R_2 C_1 C_2} / (R_1 C_1 + R_2 C_1 + R_1 C_2 (1 - K))$; at $f_c$ the phase is −90° and the gain $KQ$ | [5](05-sallen-key.md) | `figures/sallen-key-phase.svg` | `src/filter.c#sallen_key_design`, `src/filter.c#sallen_key_measure` | `tests/test_filter.c#test_cutoff_and_q`, `tests/test_filter.c#test_butterworth` |
| S12 | A sinusoidal current lagging its voltage by $\theta$ takes $P = S\cos\theta$ on average and exchanges $Q = S\sin\theta$, with $S = VI$ in rms values; $P + jQ = \tfrac12 \underline{V}\,\underline{I}^*$ | [6](06-ac-power.md) | `figures/ac-power.svg` | `src/ac_power.c#ac_power` | `tests/test_ac_power.c#test_time_averages`, `tests/test_ac_power.c#test_textbook_example` |
| S13 | $C = (Q - P\tan\theta') / \omega V^2$ in parallel gives the power factor $\cos\theta'$, keeps $P$ and lowers the source current by $\cos\theta / \cos\theta'$ | [6](06-ac-power.md) | `figures/power-factor.svg` | `src/ac_power.c#correction_capacitor` | `tests/test_ac_power.c#test_correction`, `tests/test_ac_power.c#test_correction_refuses` |

## Checks and tolerances

A voltage error is $\max_n \lvert v_n - v_n^\text{hand} \rvert$ over all nodes, divided by the largest hand-solved node voltage; a current error is $\max_k \lvert i_k - i_k^\text{hand} \rvert$ over the voltage sources, divided by the largest hand-solved source current. Every solve starts from outputs filled with NaN, a value that is not a number counts as a failure, and every comparison needs all nodes and all element currents finite.

| Test | What is compared | Tolerance |
|---|---|---|
| `test_hand_solved_networks` | four networks (divider, current-driven network, unbalanced Wheatstone bridge, floating voltage source; 10 node voltages and 4 voltage-source currents in all): the voltage error and the current error of each; all four solved | 10⁻¹²; 10⁻¹²; exact |
| `test_r2r_ladder` | ladders of 4, 12 and 24 nodes driven by 10 V: the voltage error against $E / 2^{k-1}$ on every node and the source current against $E / R$; all three solved | 10⁻¹²; 10⁻¹²; exact |
| `test_kcl_and_power_balance` | 200 random connected networks of 3 to 40 nodes with resistors from 10 Ω to 100 kΩ, one grounded and one floating voltage source and two current sources: the largest current-law residual over all nodes, divided by the largest element current, and $\lvert \sum_k (v_{a_k} - v_{b_k}) i_k \rvert / \sum_k \lvert (v_{a_k} - v_{b_k}) i_k \rvert$; all 200 networks solved and compared | 10⁻¹²; 10⁻¹²; exact |
| `test_rejects_singular_circuits` | four solvable circuits that look risky (a current source in series with a resistor, a node held only by a voltage source, a 0 V source, a source between two non-ground nodes) return 0; a floating node, a node held only by a current source, two sources in parallel, a source across one node, a non-positive, a not-a-number and an infinite resistance, a terminal out of range and fewer than two nodes return $-1$ | exact |
| `test_rc_exponential`, `test_rl_exponential`, `test_rc_network` | 200 random circuits each, 2000 steps over five time constants: the waveform against the exponential at all 2001 times, over the sum of the initial and final size | 10⁻⁶ |
| `test_trapezoidal_order` | $h = \tau/20$ to $\tau/640$: order of the largest error at each halving against 2; the error against $(h/\tau)^2 / 12e$ from $\tau/40$ on | 0.02; 1 % |
| `test_transient_refuses` | a good circuit runs; nine bad durations, step counts and stores return $-1$ | exact |
| `test_ports_by_hand` | four ports: $V_\text{th}$, $R_\text{th}$, $I_\text{n}$ and $R_\text{n}$ against the values found by series and parallel reduction | 10⁻¹² relative |
| `test_load_current` | 200 random networks of 3 to 40 nodes, a random port each, 7 loads from 1 Ω to 1 MΩ: the current in the full network against the equivalent, over the largest node voltage divided by $R_\text{th} + R_L$ | 10⁻¹⁰ |
| `test_norton` | 200 random ports: $R_\text{n} I_\text{n}$ against $V_\text{th}$, and the voltage across 1 kΩ, over the largest node voltage | 10⁻¹⁰ |
| `test_equivalent_refuses` | five bad ports return $-1$; the terminals of an ideal source have $R_\text{th} = 0$ | exact |
| `test_peak_at_rth` | 200 random networks of 3 to 40 nodes, a random port with $\lvert V_\text{th} \rvert > 0.1$ V each: the peak of the load sweep against $R_\text{th}$, its height against $V_\text{th}^2 / 4R_\text{th}$ | 0.1 %; 10⁻⁶ |
| `test_no_load_takes_more` | 20 random loads on each of 200 ports: excess of the power over $V_\text{th}^2 / 4R_\text{th}$ | 10⁻⁸ |
| `test_power_curve` | 1000 random sources and loads: the power over its maximum, its symmetry and the efficiency against the formulas | 10⁻¹² |
| `test_power_refuses` | five bad loads and ports return $-1$; one hand-solved power | exact; 10⁻¹⁴ W |
| `test_transfer_function` | 1000 random filters ($Q$ from 0.2 to 20) at a random $x$ from 0.01 to 100: distance of $H$ of the solved circuit from the formula in the complex plane, over its size | 10⁻⁹ |
| `test_cutoff_and_q` | 1000 random filters: $f_c$ and $Q$ read off the response against the design formulas; `sallen_key_design` against the same formulas | 10⁻⁹; 10⁻¹² relative |
| `test_butterworth` | one filter of $Q = 1/\sqrt 2$ at 41 frequencies: gain against $1/\sqrt{1 + x^4}$ | 10⁻⁹ relative |
| `test_ac_refuses` | an RC divider at its corner; seven bad circuits and four bad filters return $-1$ | 10⁻¹²; exact |
| `test_time_averages` | 160 random loads of four kinds simulated with 400 steps per period: averages over one period after 100 periods against $P$, $Q$, $S$ and the power factor of the phasors, over $S$ | 0.1 % |
| `test_textbook_example` | example 7.4 of Fiore, *AC Electrical Circuit Analysis*, printed with three digits | 0.5 % |
| `test_correction` | 200 random R–L loads and targets: power factor, $P$ and source current of the corrected circuit; 50 of them against a capacitor 1 % off | 10⁻⁹; exact |
| `test_correction_refuses` | seven bad calls return $-1$; one hand-solved capacitor | exact; 10⁻¹² relative |
| `test_worse_keeps_nan` | the helper `worse` that folds the largest error: `worse(NaN, 1)` and `worse(1, NaN)` are NaN, so an error seeded with NaN for a refused call stays NaN; `worse(1, 2)` and `worse(2, 1)` are 2 | exact |

## Public functions that state no law

These are plumbing; they appear here so that the check can tell "not a law" from "forgotten".

| Function | What it is |
|---|---|
| `src/svg.c#svg_plot` | writes the line and point charts of this handbook (`make theory-figs`) |
| `src/ac.c#phasor_abs`, `src/ac.c#phasor_arg` | amplitude and phase of a phasor |
