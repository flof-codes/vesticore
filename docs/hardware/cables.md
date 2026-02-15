# Headset Harness Summary (ESP32-S3 + Audio + IMUs)

## Cables & Gauges

- **Main ribbon (board ↔ board):**
  Flat ribbon cable, **10-conductor IDC, AWG 26-28**, length ≈ 20 cm.
  Connector: **AWLP 10/3,2-G** (2×5, 2.54 mm IDC header).
  Use **22 Ω series resistors** on **SCLK, MOSI, CS** near the ESP32.

- **Speaker branch (board ↔ speaker):**
  Twisted pair, **AWG 24–28**, length ≈ 6 cm.
  Lines: **SPK+ / SPK– (BTL)**.

- **Battery branch:**
  Twisted pair, **AWG 26–28**, length ≈ 6 cm.
  Lines: **VBAT / GND**.

---

## Connector Pinout (IDC 2×5, 1.27 mm)

**Viewed from cable side, pin 1 = top left, numbering like standard IDC (odd left, even right):**

```
1 SPK_R+     2 SPK_L+
3 GND        4 VBAT+
5 3V3        6 CS
7 MISO       8 SYNC_CLK
9 MOSI       10 SCLK
```

---

## Routing & SI Notes

- **VBAT + GND paired** at top → reduced loop resistance (≈0.07 Ω, <0.1 V drop @1 A).
- **Speakers grouped** and isolated from SPI by **3V3** supply line.
- **SPI cluster** (SCLK, MOSI, MISO, CS, SYNC_CLK) grouped neatly for routing.
- **3V3 decoupling**: 0.1 µF + 1 µF at each IMU.
- **22–33 Ω series resistors** on SCLK, MOSI, CS at ESP32 side.
- Keep **twists** in speaker and battery branch wires (≥2–3 twists per 10 cm).

----------------- OLD -------------------------------

# Headset Harness Summary (ESP32-S3 + Audio + IMUs)

## Cables & Gauges

- **SPI/IMU bundle (right → left):** _Shielded 7–8-conductor_, **AWG 30**.
  Lines: **3V3, GND, SCLK, COPI(MOSI), POCI(MISO), CS, INT2** (+ shield/drain).
  Shield → **board GND at controller end** (optional 0 Ω/100 nF at IMU end).
- **Speaker pair (right → left):** _Twisted pair_, **AWG 28**, **BTL** (**SPK+ / SPK–**, no ground).
- **Battery pair (right → left):** _Twisted pair_, **AWG 28**, **VBAT / GND**.

> AWG 28 for power/audio is acceptable for short runs (≈≤20 cm). Keep pairs tightly twisted to minimize EMI and drop.

## Connectors (compact + robust)

- **SPI/IMU:** **JST-SH, 1.0 mm, 8-pin**
  Header: _SM08B-SRSS-TB_, Housing: _SHR-08V-S-B_, Contacts: _SSH-003T-P0.2_ (28–32 AWG).
- **Speaker:** **JST-GH, 1.25 mm, 2-pin**
  Header: _SM02B-GHS-TBT_, Housing: _GHR-02V-S_, Contacts: _SSGH-002T-P0.2_ (26–28 AWG; works with soft 28 AWG).
- **Battery:** **JST-GH, 1.25 mm, 2-pin** (same parts as speaker).

## Suggested Pinouts

**JST-SH-8 (SPI/IMU):**

```
1 GND(return)  2 SCLK  3 GND(shield/drain)
4 COPI(MOSI)   5 POCI(MISO)  6 CS  7 INT2  8 3V3
```

**JST-GH-2 (Speaker):** `1 SPK+  2 SPK–`
**JST-GH-2 (Battery):** `1 VBAT  2 GND`

## Routing & SI Notes

- Route **battery (bottom)**, **SPI (middle)**, **speaker (top)**; cross at **90°** if needed.
- **Twist** speaker and battery pairs (≥2–3 twists/10 cm).
- Place **22–33 Ω series** on **SCLK** (and COPI if needed) near the MCU.
- Local decoupling at IMU: **0.1 µF + 1 µF** close to 3V3 pin.
