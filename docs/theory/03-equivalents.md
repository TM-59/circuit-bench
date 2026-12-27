# 3. Thevenin and Norton equivalents

Seen from two of its nodes, a network of any size made of resistors and sources behaves like one source and one resistor. Two numbers then replace the whole network for every load that may be connected. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S06 — Thevenin: one voltage source and one resistance

**Statement.** Let $a$ and $b$ be two nodes of a circuit that has a unique solution (S03). There are a voltage $V_\text{th}$ and a resistance $R_\text{th}$ such that every load $R_L$ between $a$ and $b$ carries the current

$$i = \frac{V_\text{th}}{R_\text{th} + R_L},$$

where $V_\text{th}$ is the voltage $v_a - v_b$ without a load and $R_\text{th}$ the resistance between $a$ and $b$ with all voltage sources replaced by wires and all current sources removed.

![Load current of the Wheatstone bridge with the full network and with the equivalent](figures/thevenin.svg)

*Figure: the Wheatstone bridge of S01 ($E = 12$ V, arms of 100, 200, 300 and 100 Ω) seen from its middle, $V_\text{th} = 5$ V and $R_\text{th} = 425/3$ Ω: the current through a load, from `mna_solve` with the whole bridge (dots) and from the equivalent (line).*

**Assumptions and where they break.** Everything inside the network is linear; the load may be anything. With a diode inside, the equivalent holds only around one operating point. The equivalent describes the outside only: it does not give the power dissipated inside, which for $R_L = \infty$ is not even zero.

**Derivation outline.** The solution of the linear system of S01 depends linearly on its right-hand side. Let the port drive the current $i$ out of $a$ and into $b$: $v_a - v_b$ is the part due to the inner sources, $V_\text{th}$, plus a part proportional to $i$ alone, $-R_\text{th}\,i$, found with the inner sources at zero. A load adds $v_a - v_b = R_L\,i$. The theorem and the recipe are in Fiore, *DC Electrical Circuit Analysis* (version 1.0.14), section 6.4.

**Code.** `thevenin_equivalent` in `src/equivalent.c` solves the network twice: as it is, and with its sources at zero and 1 A driven through the port.

**Check.** `test_ports_by_hand`: $V_\text{th}$, $R_\text{th}$ and $I_\text{n}$ of four ports, found by series and parallel reduction, are reproduced within $10^{-12}$ relative. `test_load_current`: for 200 random networks of 3 to 40 nodes, a random port each and loads from 1 Ω to 1 MΩ, the current through the load in the full network and $V_\text{th} / (R_\text{th} + R_L)$ differ by at most $10^{-10}$ of the largest node voltage over $R_\text{th} + R_L$. Measured: the ports within $2.0 \times 10^{-16}$, the load currents within $4.1 \times 10^{-12}$.

## S07 — Norton: the same port as a current source

**Statement.** If $R_\text{th} > 0$, the network is also equivalent to a current source $I_\text{n}$ in parallel with $R_\text{n} = R_\text{th}$, where $I_\text{n}$ is the current through a wire from $a$ to $b$, and

$$V_\text{th} = R_\text{th}\,I_\text{n}.$$

The possible pairs of voltage and current at the port lie on the straight line from $(0, I_\text{n})$ to $(V_\text{th}, 0)$.

![Voltage and current at the middle of the bridge for loads from a short to an open circuit](figures/norton.svg)

*Figure: voltage and current at the port of the figure above for loads from 1 Ω to 100 kΩ, from `mna_solve` with the whole bridge (dots), and the line between the short-circuit current of `norton_equivalent` and the open-circuit voltage of `thevenin_equivalent`.*

**Assumptions and where they break.** Those of S06. Between the terminals of an ideal voltage source $R_\text{th} = 0$: there is no Norton equivalent, since a wire would close a loop of voltage sources.

**Derivation outline.** Put $R_L = 0$ in S06: $I_\text{n} = V_\text{th} / R_\text{th}$. A current source $I_\text{n}$ with $R_\text{n}$ in parallel gives the port voltage $R_\text{n}(I_\text{n} - i) = V_\text{th} - R_\text{th}\,i$, the line of S06. Fiore, section 6.5.

**Code.** `norton_equivalent` in `src/equivalent.c` measures $I_\text{n}$ through a voltage source of 0 V between $a$ and $b$, not from $V_\text{th}$.

**Check.** `test_norton`: for 200 random ports $R_\text{n} I_\text{n}$ equals $V_\text{th}$ and the voltage across 1 kΩ of the Norton equivalent equals that in the full network within $10^{-10}$ of the largest node voltage; `test_ports_by_hand` compares $I_\text{n}$ with the short-circuit currents found by hand. `test_equivalent_refuses`: equal, missing and undetermined nodes are refused, and so is a short circuit across an ideal source, whose Thevenin resistance is exactly 0. Measured: $R_\text{n} I_\text{n}$ within $1.8 \times 10^{-14}$, the load voltage within $2.5 \times 10^{-15}$.
