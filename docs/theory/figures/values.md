# Measured values

Written by `make theory-figs` (tests/theory_figs.c); do not edit by hand.

| Figure | Point | Value |
|---|---|---|
| bridge.svg | Wheatstone bridge, lower right arm 100 ohm | v2 = 6.260869565217 V (hand 144/23 = 6.260869565217 V), v3 = 4.956521739130 V (hand 114/23 = 4.956521739130 V) |
| bridge.svg | Wheatstone bridge, 25 arms from 10 to 1000 ohm | largest node voltage difference from the Thevenin formula 3.0e-16 of E |
| ladder.svg | R-2R ladder, 24 nodes, R = 1 kohm, E = 10 V | v_24 = 1.192092896e-06 V (E / 2^23 = 1.192092896e-06 V); largest node error 4.4e-17 of E; source current 10.000000000000 mA (E / R = 10 mA) |
| balance.svg | 200 random networks of 3 to 40 nodes | largest current-law residual 8.6e-14 of the largest element current; largest power imbalance 9.8e-14 |
| transient.svg | capacitor charging, V | 0.993262071 after 5 tau; at most 1.9e-07 from the exponential over 2000 steps |
| transient.svg | capacitor discharging, V | 0.006737929 after 5 tau; at most 1.9e-07 from the exponential over 2000 steps |
| transient.svg | inductor, 0.6 V applied, mA | 0.595957242 after 5 tau; at most 1.1e-07 from the exponential over 2000 steps |
| trapezoidal.svg | h = tau / 5 | error 1.2316e-03, (h / tau)^2 / 12e = 1.2263e-03 |
| trapezoidal.svg | h = tau / 80 | error 4.7902e-06, (h / tau)^2 / 12e = 4.7901e-06 |
| trapezoidal.svg | h = tau / 1280 | error 1.8711e-08, (h / tau)^2 / 12e = 1.8711e-08 |
| thevenin.svg | bridge seen from its middle | Vth = 5.000000000000 V, Rth = 141.666666667 ohm (hand 425/3 = 141.666666667); 21 loads within 1.5e-14 of the short-circuit current |
| norton.svg | bridge seen from its middle | In = 35.294117647 mA (hand 3/85 A = 35.294117647 mA), Rn = 141.666666667 ohm |
| load-power.svg | bridge, load in the middle | peak at 141.666667 ohm (Rth = 141.666667), 44.117647059 mW (Vth^2 / 4 Rth = 44.117647059 mW) |
| power-curve.svg | load of 50 ohm on 50 ohm | power 1.000000 of the maximum, efficiency 0.500000 |
| power-curve.svg | load of 5000 ohm on 50 ohm | power 0.039212 of the maximum, efficiency 0.990099 |
| sallen-key.svg | designed for 1 kHz and Q = 0.500000 | circuit: fc = 1000.000000000 Hz, Q = 0.500000000; -6.0206 dB at fc, -80.0009 dB at 100 fc |
| sallen-key.svg | designed for 1 kHz and Q = 0.707107 | circuit: fc = 1000.000000000 Hz, Q = 0.707106781; -3.0103 dB at fc, -80.0000 dB at 100 fc |
| sallen-key.svg | designed for 1 kHz and Q = 3.000000 | circuit: fc = 1000.000000000 Hz, Q = 3.000000000; 9.5424 dB at fc, -79.9992 dB at 100 fc |
| ac-power.svg | 1 V, 100 ohm + j100 ohm | P = 2.500000 mW, Q = 2.500000 mvar, S = 3.535534 mVA, power factor 0.707107; average of the waveform 2.499949 mW |
| power-factor.svg | 3 ohm + j4 ohm, C = 0 of Q / (omega V^2) = 509.295818 uF | power factor 0.600000, current 1.000000 of that without C |
| power-factor.svg | 3 ohm + j4 ohm, C = 1 of Q / (omega V^2) = 509.295818 uF | power factor 1.000000, current 0.600000 of that without C |
