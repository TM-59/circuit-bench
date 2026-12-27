# circuit-bench

Circuit analysis and power electronics in C11: nodal analysis, transients, filters, op-amps and converters, each checked against theory.

Plain C11 with only `libm`. Every law, formula or theorem the code relies on is stated in the theory handbook ([docs/theory](docs/theory/README.md)) with a figure, the function that implements it and the test that checks it numerically.

## Models

### Modified nodal analysis

Kirchhoff's current law at every node, Kirchhoff's voltage law through the node voltages and Ohm's law make one linear system, $\begin{bmatrix} G & B \\ B^\mathsf{T} & 0 \end{bmatrix} \begin{bmatrix} v \\ j \end{bmatrix} = \begin{bmatrix} s \\ e \end{bmatrix}$, with a row for each node and each voltage source. `mna_solve` assembles it from a list of resistors, voltage sources and current sources, refuses circuits that have no unique solution (a node not joined to ground by resistors and voltage sources, or a loop of voltage sources), solves it by Gaussian elimination with partial pivoting and returns the node voltages and the current of every element ([src/circuit.c](src/circuit.c), theory in [docs/theory/01-nodal-analysis.md](docs/theory/01-nodal-analysis.md)).

![Wheatstone bridge node voltages against the lower right arm](docs/theory/figures/bridge.svg)

![Node voltages of an R-2R ladder](docs/theory/figures/ladder.svg)

What `make test` compares with theory (measured on the current code):

| Check | Measured | Theory | Tolerance |
|---|---|---|---|
| Divider, current-driven network, Wheatstone bridge, floating source: 10 node voltages | largest error $7.4 \times 10^{-17}$ of the largest node voltage | solved by hand, e.g. $v_2 = 144/23$ V, $v_3 = 114/23$ V in the bridge | 10⁻¹² |
| The same networks: 4 voltage-source currents | largest error $1.7 \times 10^{-16}$ of the largest source current | solved by hand, e.g. $-93/1150$ A in the bridge | 10⁻¹² |
| R–2R ladders of 4, 12 and 24 nodes, $E = 10$ V | largest node error $4.4 \times 10^{-17}$ of $E$ | $v_k = E / 2^{k-1}$ | 10⁻¹² |
| The same ladders: source current | within $1.7 \times 10^{-16}$ of 10 mA | $E / R$ | 10⁻¹² |
| 200 random networks of 3 to 40 nodes: current law at every node | largest residual $8.6 \times 10^{-14}$ of the largest element current | 0 | 10⁻¹² |
| The same networks: Tellegen's power balance | largest imbalance $9.8 \times 10^{-14}$ | $\sum_k (v_{a_k} - v_{b_k})\, i_k = 0$ | 10⁻¹² |
| Solvability | 4 of 4 well-posed circuits solved; 4 singular circuits and 5 bad inputs refused | unique exactly when every node reaches ground and the sources form no loop | exact |

### RC and RL transients

`transient_run` turns every capacitor into a resistor $h/2C$ and every inductor into a resistor $2L/h$, each with a current source that carries its past (the trapezoidal rule), and lets `mna_solve` do each step. With one capacitor or inductor the waveform is an exponential with $\tau = RC$ or $L/R$ ([src/transient.c](src/transient.c), theory in [docs/theory/02-transients.md](docs/theory/02-transients.md)).

![Capacitor voltage and inductor current after a step](docs/theory/figures/transient.svg)

| Check | Measured | Theory | Tolerance |
|---|---|---|---|
| 600 random RC and RL circuits, 2000 steps over $5\tau$ | within $1.9 \times 10^{-7}$ of the initial and final size | the exponential | 10⁻⁶ |
| Largest error for $h = \tau/40$ to $\tau/640$ | within 0.007 % | $(h/\tau)^2 / 12e$ | 1 % |

### Thevenin and Norton equivalents

Seen from two nodes, any network of resistors and sources acts on a load like one voltage source $V_\text{th}$ with a series resistance $R_\text{th}$, or like one current source $I_\text{n} = V_\text{th} / R_\text{th}$ with $R_\text{th}$ in parallel. `thevenin_equivalent` and `norton_equivalent` find both by solving the network ([src/equivalent.c](src/equivalent.c), theory in [docs/theory/03-equivalents.md](docs/theory/03-equivalents.md)).

![Load current of the Wheatstone bridge with the full network and with the equivalent](docs/theory/figures/thevenin.svg)

| Check | Measured | Theory | Tolerance |
|---|---|---|---|
| Four ports: $V_\text{th}$, $R_\text{th}$, $I_\text{n}$ | within $2.0 \times 10^{-16}$ | solved by hand | 10⁻¹² |
| 200 random networks of 3 to 40 nodes, 7 loads each: current with the full network | within $4.1 \times 10^{-12}$ of the largest node voltage over $R_\text{th} + R_L$ | $V_\text{th} / (R_\text{th} + R_L)$ | 10⁻¹⁰ |
| The same networks: $R_\text{n} I_\text{n}$ | within $1.8 \times 10^{-14}$ of the largest node voltage | $V_\text{th}$ | 10⁻¹⁰ |

### Maximum power transfer

A load takes $P = V_\text{th}^2 R_L / (R_\text{th} + R_L)^2$, the most at $R_L = R_\text{th}$, where half of the power of the source is lost inside it. `peak_load` finds that load by sweeping it over the full network, without the equivalent ([src/power.c](src/power.c), theory in [docs/theory/04-maximum-power.md](docs/theory/04-maximum-power.md)).

![Power taken by a load in the middle of the bridge](docs/theory/figures/load-power.svg)

| Check | Measured | Theory | Tolerance |
|---|---|---|---|
| 200 random networks: load at the peak of the sweep | within $6.8 \times 10^{-7}$ | $R_\text{th}$ | 0.1 % |
| The same: height of the peak | within $4.0 \times 10^{-13}$ | $V_\text{th}^2 / 4R_\text{th}$ | 10⁻⁶ |
| 1000 random sources and loads: power and efficiency | within $1.2 \times 10^{-14}$ | $4x/(1+x)^2$, $x/(1+x)$ | 10⁻¹² |

### Active filters with op-amps

`ac_solve` solves a circuit of resistors, capacitors, inductors, sources and ideal op-amps at one frequency with phasors. The Sallen–Key low-pass built with it has the gain $H = K / (1 - x^2 + jx/Q)$, $x = f/f_c$ ([src/ac.c](src/ac.c), [src/filter.c](src/filter.c), theory in [docs/theory/05-sallen-key.md](docs/theory/05-sallen-key.md)).

![Gain of three Sallen-Key filters against frequency](docs/theory/figures/sallen-key.svg)

| Check | Measured | Theory | Tolerance |
|---|---|---|---|
| 1000 random filters: frequency where the solved circuit has −90° | within $3.8 \times 10^{-15}$ | $f_c = 1 / 2\pi\sqrt{R_1 R_2 C_1 C_2}$ | 10⁻⁹ |
| The same: gain there over the gain far below | within $1.2 \times 10^{-11}$ | $Q$ of the design formula | 10⁻⁹ |
| 1000 random filters and frequencies: $H$ | within $4.3 \times 10^{-13}$ | the transfer function | 10⁻⁹ |

### AC power and the power factor

With phasors the average power of a load is $P = S\cos\theta$ and the power that only flows back and forth $Q = S\sin\theta$. A capacitor $C = (Q - P\tan\theta') / \omega V^2$ in parallel raises the power factor to $\cos\theta'$ and lowers the source current ([src/ac_power.c](src/ac_power.c), theory in [docs/theory/06-ac-power.md](docs/theory/06-ac-power.md)).

![Voltage, current and power of an inductive load over two periods](docs/theory/figures/ac-power.svg)

| Check | Measured | Theory | Tolerance |
|---|---|---|---|
| 160 simulated loads: averages over one period | within 0.0023 % of $S$ | $P$, $Q$, $S$ and power factor of the phasors | 0.1 % |
| Example 7.4 of Fiore, *AC Electrical Circuit Analysis* | 3.028 VA, 2.214 W, 2.065 var | 3.03 VA, 2.22 W, 2.07 var (printed) | 0.5 % |
| 200 random loads corrected with a capacitor: power factor | within $4.5 \times 10^{-16}$ | the target | 10⁻⁹ |

## Running

```sh
make               # build the tests and the figure generator
make test          # the models against theory (under a second)
make check         # build, tests and the theory handbook check
make theory-figs   # regenerate docs/theory/figures and values.md
make theory-check  # docs/theory against the code
```

Needs a C11 compiler and `make`; the handbook check needs Python 3 (standard library only).

## Planned models

Electrical circuits and power electronics: Buck converter averaged model, Three-phase power, Transmission line reflections.

## License

MIT, see [LICENSE](LICENSE).
