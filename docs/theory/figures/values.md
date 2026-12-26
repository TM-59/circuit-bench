# Measured values

Written by `make theory-figs` (tests/theory_figs.c); do not edit by hand.

| Figure | Point | Value |
|---|---|---|
| bridge.svg | Wheatstone bridge, lower right arm 100 ohm | v2 = 6.260869565217 V (hand 144/23 = 6.260869565217 V), v3 = 4.956521739130 V (hand 114/23 = 4.956521739130 V) |
| bridge.svg | Wheatstone bridge, 25 arms from 10 to 1000 ohm | largest node voltage difference from the Thevenin formula 3.0e-16 of E |
| ladder.svg | R-2R ladder, 24 nodes, R = 1 kohm, E = 10 V | v_24 = 1.192092896e-06 V (E / 2^23 = 1.192092896e-06 V); largest node error 4.4e-17 of E; source current 10.000000000000 mA (E / R = 10 mA) |
| balance.svg | 200 random networks of 3 to 40 nodes | largest current-law residual 8.6e-14 of the largest element current; largest power imbalance 9.8e-14 |
