# circuit-bench

Circuit analysis and power electronics in C11: nodal analysis, transients, filters, op-amps and converters, each checked against theory.

Plain C11 with only `libm`. Every law, formula or theorem the code relies on is stated in the theory handbook (`docs/theory`) with a figure, the function that implements it and the test that checks it numerically.

## Status

Work in progress. The first model and the theory handbook skeleton come in M1.

## Planned models

Electrical circuits and power electronics: Modified nodal analysis solver, RC and RL transients, Thevenin and Norton equivalents, Maximum power transfer, Active filters with op-amps, AC phasor analysis and power factor, Buck converter averaged model, Three-phase power, Transmission line reflections.

## License

MIT, see [LICENSE](LICENSE).
