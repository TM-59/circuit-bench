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

Electrical circuits and power electronics: Modified nodal analysis solver, RC and RL transients, Thevenin and Norton equivalents, Maximum power transfer, Active filters with op-amps, AC phasor analysis and power factor, Buck converter averaged model, Three-phase power, Transmission line reflections.

## License

MIT, see [LICENSE](LICENSE).
