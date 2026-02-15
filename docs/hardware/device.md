# VestiCore Device

> **Hardware Version**: 0.1.0 (Seed Studio ESP32S3 Plus baseline)
> **Pin Layout**: See [pin-layout.md](pin-layout.md) for detailed pin assignments

# Hardware Components

- Seed Studio ESP32S3 Plus
- 2x MAX98357A
- 2x LSM6DSV16X
- 2x Adafruit Bone Conduction Speaker

# Battery choice

**Prototype (now):** **Pichler FliteZone 1S 250 mAh, 20C** — \~**32 × 21 × 8 mm**.

- **Why:** Easy to buy; covers **0.9–1.0 A** (20C × 0.25 Ah = **5 A** headroom).
- **Downsides / implications:**

  - **8 mm thickness** → tighter enclosure; potential comfort issue at the ear.
  - RC-oriented pack; documentation for compliance usually sparse on retail pages.
  - High-rate chemistry typically trades **energy density & cycle life** for current capability.

**Production target:** **EEMB LP602030HA, 260 mAh, 10C** — \~**20.5 × 32.0 × 6.3 mm**.

- **Why:** Meets **1 A** comfortably (**2.6 A** headroom) with a **thinner** profile; proper OEM line with formal specs.
- **Implications:** OEM procurement (quotes/MOQs, lead times). Plan to secure full compliance documentation.
- **Connector Type:** Molex PicoBlade 1.25 mm, 2-pin connector — often listed as “Molex 51005

**EU removability (from 18 Feb 2027):**

- Design the headset so the battery is **user-replaceable with standard tools** (no glue/heat), and include clear replacement instructions. (Not for prototype)

**Runtime check (example):**

- At **1.0 A**, **250 mAh** → ideal **0.25 h = 15 min** (real-world \~10–13 min).
- At **0.6 A**, \~**25 min** ideal (real-world \~18–22 min).

**Decision note:**

- **Prototype:** use Pichler FliteZone; **no easy replacement** mechanism for speed.
- **Production:** switch to LP602030HA (or similar high-rate thin pouch) and **design for user-replaceable battery**.

## Battery Protection System

**Protection Architecture:**
Both battery choices (Pichler FliteZone & EEMB LP602030HA) are **bare cells without integrated protection circuits**. VestiCore implements a **three-tier protection system**:

**Tier 1 - Firmware Startup Check (3.3V threshold):**

- **Location:** Very early in `setup()` before peripheral initialization
- **Threshold:** 3.3V minimum for startup
- **Behavior:** If battery < 3.3V, immediately enters deep sleep (prevents boot loops)
- **Purpose:** Prevents boot loop oscillation when battery is low but above hardware thresholds
- **Recovery:** User presses power button after charging above 3.3V

**Tier 2 - Hardware Supervisor (2.93V cutoff):**

- **Component:** TPS3809K33DBVR (2.93V typical threshold supervisor IC, SOT-23-3)
- **Threshold Range:** 2.87V min, 2.93V typical, 2.99V max
- **Hysteresis:** 40mV typical
- **Connection:** Monitors VBAT, pulls ESP32 EN pin low when battery < 2.93V
- **Purpose:** Hardware backup if firmware check fails or is bypassed
- **Recovery:** Auto-restart when battery voltage rises above ~2.97V during charging

**Tier 3 - Emergency Protection (2.5V cutoff):**

- **Component:** SGM40567-4.2XG/TR battery protection IC + LMBF4N10D5T5G dual MOSFETs
- **Function:** Complete battery disconnect at 2.5V, overcharge protection at 4.2V, overcurrent/short protection
- **Purpose:** Absolute safety backstop, prevents catastrophic battery damage

**Charging & Overvoltage Protection:**

- **Charge Controller:** Integrated on ESP32-S3 board
- **Charge Current:** 110mA (0.42C rate for 260mAh battery) - set by resistor network
- **Charge Termination:** 4.2V ±25mV (SGM40567 hardware cutoff)
- **Overvoltage Protection:** SGM40567 disconnects battery if voltage exceeds 4.2V
- **Charge Time:** ~2.5-3 hours to full charge
- **Power Path:** PMOS + Schottky diode automatically select between USB and battery power
- **USB Present:** System runs from USB, battery charges simultaneously
- **USB Removed:** Seamless switch to battery power
