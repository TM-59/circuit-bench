# 1. Modified nodal analysis

A circuit of resistors and sources is fully described by two laws and one constitutive relation: Kirchhoff's current law (the currents leaving a node add up to zero), Kirchhoff's voltage law (the voltages around a loop add up to zero) and Ohm's law ($v = R\,i$). Writing the voltages as differences of node voltages satisfies the voltage law automatically, and what remains is one linear equation per node plus one per voltage source. This is modified nodal analysis (MNA), the formulation at the heart of SPICE. The model assembles and solves that system and compares the result with networks solved by hand. Every measured number quoted here is taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S01 — Kirchhoff's laws as one linear system: hand-solved networks

**Statement.** Take a circuit with nodes $0, 1, \dots, N$ (node 0 is ground), resistors $R_k > 0$, voltage sources $E_m$ and current sources $J_l$. Let $v = (v_1, \dots, v_N)$ be the node voltages and $j = (j_1, \dots, j_M)$ the currents through the $M$ voltage sources (from $a$ to $b$). Kirchhoff's current law at nodes $1..N$, with every resistor current written by Ohm's law as $(v_a - v_b) / R$, and the source equations $v_a - v_b = E_m$ form the linear system

$$\begin{bmatrix} G & B \\ B^\mathsf{T} & 0 \end{bmatrix} \begin{bmatrix} v \\ j \end{bmatrix} = \begin{bmatrix} s \\ e \end{bmatrix},$$

where $G$ is the conductance matrix ($G_{nn}$ is the sum of the conductances at node $n$, $G_{nm} = -1/R$ for a resistor between $n$ and $m$), $B_{nm} = +1$ if node $n$ is terminal $a$ of source $m$ and $-1$ if it is terminal $b$, $s_n$ is the net current the current sources drive into node $n$, and $e = (E_1, \dots, E_M)$. Its solution is the unique set of node voltages and source currents that obeys both of Kirchhoff's laws and Ohm's law, so it reproduces the values found by hand:

| Network | Hand-solved values |
|---|---|
| Divider: $E = 10$ V at node 1, 1 kΩ from 1 to 2, 3 kΩ from 2 to ground | $v_1 = 10$ V, $v_2 = 7.5$ V, source current $-2.5$ mA |
| Current-driven: 2 mA into node 1, 1 kΩ from 1 to ground, 1 kΩ from 1 to 2, 1 kΩ from 2 to ground | $v_1 = 4/3$ V, $v_2 = 2/3$ V |
| Wheatstone bridge: $E = 12$ V at node 1; 100 Ω from 1 to 2, 200 Ω from 2 to ground, 300 Ω from 1 to 3, 100 Ω from 3 to ground, 50 Ω from 2 to 3 | $v_2 = 144/23$ V, $v_3 = 114/23$ V, source current $-93/1150$ A |
| Floating source: $E_1 = 10$ V at node 1, 1 kΩ from 1 to 2, $E_2 = 4$ V from 2 ($+$) to 3, 1 kΩ from 3 to ground | $v_2 = 7$ V, $v_3 = 3$ V, currents $-3$ mA ($E_1$) and $+3$ mA ($E_2$, which absorbs power) |

![Wheatstone bridge node voltages against the lower right arm](figures/bridge.svg)

*Figure: the node voltages $v_2$ and $v_3$ of the Wheatstone bridge of the table as the resistor from node 3 to ground sweeps from 10 Ω to 1 kΩ, from the hand-solved Thevenin formula (lines) and from `mna_solve` (dots).*

**Assumptions and where they break.** The elements are ideal and linear: resistors obey Ohm's law at every current, sources hold their value whatever the load, and wires have no resistance. The circuit is at DC (or the network is purely resistive), so there are no capacitors or inductors and no time dependence; those are later models. Real sources have internal resistance, and real resistors change with temperature and self-heating.

**Derivation outline.** Kirchhoff's current law at node $n$ says that the resistor currents and the source currents leaving $n$ add up to the current driven in by the current sources: $\sum_{R \ni n} (v_n - v_m) / R + \sum_m B_{nm} j_m = s_n$, which is row $n$ of $G v + B j = s$. Expressing every branch voltage as $v_a - v_b$ makes the voltage law hold around every loop, since the differences telescope. The source rows $B^\mathsf{T} v = e$ add the constraints of the voltage sources. The reference values come from the usual hand methods (Nilsson and Riedel, *Electric Circuits*, chapters 3 and 4): series and parallel reduction for the divider and the current-driven network ($v_1 = 2\,\text{mA} \times (1\,\text{k}\Omega \parallel 2\,\text{k}\Omega)$); for the bridge, the Thevenin equivalents of the two arms, $V_2 = 8$ V behind $200/3$ Ω and $V_3 = 3$ V behind $75$ Ω, drive $i = (V_2 - V_3) / (200/3 + 75 + 50) = 3/115$ A through the 50 Ω resistor, so $v_2 = V_2 - (200/3)\,i$ and $v_3 = V_3 + 75\,i$; the floating source sits in a single loop that carries $(10 - 4)\,\text{V} / 2\,\text{k}\Omega = 3$ mA. MNA itself is due to Ho, Ruehli and Brennan, *IEEE Transactions on Circuits and Systems* 22 (1975) 504–509.

**Code.** `mna_solve` in `src/circuit.c` stamps each resistor into $G$, each voltage source into $B$, $B^\mathsf{T}$ and $e$, and each current source into $s$, solves the system of size $N + M$ by Gaussian elimination with partial pivoting, and returns the node voltages ($v_0 = 0$) and the current of every element: $(v_a - v_b) / R$ for a resistor, $j_m$ for a voltage source, $J$ for a current source.

**Check.** `test_hand_solved_networks`: for each of the four networks the node voltages agree with the hand-solved values to $10^{-12}$ of the largest node voltage and the source currents to $10^{-12}$ of the largest source current, with every node voltage and element current finite. Measured: largest voltage error $7.4 \times 10^{-17}$ (the bridge) and largest current error $1.7 \times 10^{-16}$; on the bridge $v_2 = 6.260869565217$ V and $v_3 = 4.956521739130$ V, equal to $144/23$ and $114/23$ in all 13 digits printed; over the 25 arms of the figure the largest difference from the Thevenin formula is $3.0 \times 10^{-16}$ of $E$.

## S02 — The R–2R ladder: the voltage halves at every step

**Statement.** An R–2R ladder of $n$ nodes has a resistor $R$ between nodes $k$ and $k + 1$ ($k = 1, \dots, n - 1$), a resistor $2R$ from every node to ground and one more $2R$ from node $n$ to ground. Driven by a voltage source $E$ at node 1,

$$v_k = \frac{E}{2^{k-1}}, \qquad k = 1, \dots, n, \qquad \text{and the source delivers } \frac{E}{R}.$$

![Node voltages of an R-2R ladder](figures/ladder.svg)

*Figure: $\log_2 (v_k / 1\,\text{V})$ against the node index $k$ for a 24-node ladder with $R = 1$ kΩ driven by $E = 10$ V, from $E / 2^{k-1}$ (line) and from `mna_solve` (dots); the slope is $-1$.*

**Assumptions and where they break.** Those of S01, with resistors exactly in the ratio 1 : 2. In a real ladder (the R–2R digital-to-analogue converter) the resistor tolerance limits how many halvings stay accurate; in the model only rounding does, and the check measures it relative to $E$.

**Derivation outline.** Let $R_k$ be the resistance to ground at node $k$ of its shunt $2R$ together with everything to its right. At the far end $R_n = 2R \parallel 2R = R$, and if $R_{k+1} = R$ then $R_k = 2R \parallel (R + R_{k+1}) = 2R \parallel 2R = R$; so $R_k = R$ for every $k$ by induction. Each series $R$ therefore forms a divider with $R_{k+1} = R$ below it, $v_{k+1} = v_k\, R_{k+1} / (R + R_{k+1}) = v_k / 2$, and the source sees $R_1 = R$ and delivers $E / R$. See Horowitz and Hill, *The Art of Electronics*, section on R–2R ladders.

**Code.** `mna_solve` in `src/circuit.c`, as in S01; the test builds the ladder as a list of elements.

**Check.** `test_r2r_ladder`: for ladders of 4, 12 and 24 nodes with $R = 1$ kΩ and $E = 10$ V, every node voltage agrees with $E / 2^{k-1}$ to $10^{-12}$ of $E$ and the source current with $E / R$ to $10^{-12}$ relative, with all values finite. Measured: largest node error $4.4 \times 10^{-17}$ of $E$ for all three ladders, $v_{24} = 1.192092896 \times 10^{-6}$ V against $E / 2^{23} = 1.192092896 \times 10^{-6}$ V, and a source current within $1.7 \times 10^{-16}$ of 10 mA.

## S03 — A unique solution exactly when the circuit is well posed; KCL and power balance

**Statement.** With every resistance positive, the MNA system has a unique solution if and only if (i) every node is joined to ground by a path of resistors and voltage sources, and (ii) the voltage sources form no loop (in particular no source has both terminals on the same node and no two sources are in parallel). A node reached only through current sources has an undetermined voltage, and a loop of voltage sources has an undetermined circulating current. When the solution is unique it satisfies Kirchhoff's current law at every node,

$$\sum_{k:\,a_k = n} i_k - \sum_{k:\,b_k = n} i_k = 0, \qquad n = 0, \dots, N,$$

and Tellegen's theorem: $\sum_k (v_{a_k} - v_{b_k})\, i_k = 0$ over all elements, so the power the sources deliver equals the power the resistors dissipate.

![Kirchhoff residuals and power balance of random networks](figures/balance.svg)

*Figure: for 200 random connected networks of 3 to 40 nodes, $\log_{10}$ of the largest current-law residual over the largest element current and of the relative power imbalance, against the number of nodes, with the tolerance $10^{-12}$ as a grey line; a residual of exactly 0 is drawn at $-18$.*

**Assumptions and where they break.** Positive resistances: with negative resistances (as in linearised active devices) the matrix can be singular even in a well-posed circuit, and condition (i)–(ii) is no longer sufficient. Ideal voltage sources in a loop and ideal current sources in a cut set are contradictions or ambiguities of the idealisation; a real source has an internal resistance that removes them. The residuals are limited by rounding: they grow with the condition number of the system, which grows with the spread of the resistances.

**Derivation outline.** If (i) fails, the voltages of the nodes cut off from ground can all be shifted together without changing any current, so the solution is not unique; if (ii) fails, a current can circulate around the loop of sources without changing any voltage. Conversely, if both hold, contract the voltage sources: they form a forest, so their constraints are independent and leave a reduced resistive network connected to ground, whose reduced conductance matrix is symmetric positive definite (a weighted graph Laplacian with the ground row and column removed), hence nonsingular; see Vlach and Singhal, *Computer Methods for Circuit Analysis and Design*, chapter 4. Tellegen's theorem follows from the two laws alone: $\sum_k (v_{a_k} - v_{b_k}) i_k = \sum_n v_n \bigl( \sum_{a_k = n} i_k - \sum_{b_k = n} i_k \bigr) = 0$ (Penfield, Spence and Duinker, *Tellegen's Theorem and Electrical Networks*, 1970).

**Code.** `mna_solve` in `src/circuit.c` checks (i) and (ii) with two union–find passes over the elements before it assembles the system, and returns $-1$ when either fails, for fewer than two nodes, a terminal out of range, an unknown element kind, a resistance that is not a positive finite number or a source value that is not finite; it also returns $-1$ if a pivot vanishes.

**Check.** `test_kcl_and_power_balance`: for 200 random connected networks (seeded, so the run is reproducible), the largest current-law residual is at most $10^{-12}$ of the largest element current and the power imbalance at most $10^{-12}$ of $\sum_k \lvert (v_{a_k} - v_{b_k}) i_k \rvert$, and all 200 networks are solved and compared. `test_rejects_singular_circuits`: four solvable circuits that look risky are solved, and the four singular circuits and five kinds of bad input are refused. Measured: largest current-law residual $8.6 \times 10^{-14}$ and largest power imbalance $9.8 \times 10^{-14}$ over the 200 networks, all 200 solved; 4 of 4 well-posed circuits solved and 9 of 9 refusals.
