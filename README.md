 ---
  # VestiCore

  **An open-source research platform for head-mounted multimodal feedback in balance training.**

  > Code coming soon. This repository is being prepared for public release.

  ---

  ## What is VestiCore?

  VestiCore is a complete balance training platform designed for researchers, clinicians, and developers. It provides real-time multimodal biofeedback during balance exercises using a head-mounted wearable device.

  The platform targets **healthy older adults** who experience increased fall risk due to age-related decline in balance function.

  The platform enables users to:
  - **Train balance** with real-time audio, visual, and haptic feedback based on head orientation
  - **Design custom exercises** with configurable feedback parameters, target zones, and timing
  - **Build structured programs** combining exercises, rest periods, and questionnaires
  - **Capture session data** for analysis and research purposes
  - **Analyze outcomes** with built-in visualization and statistical tools

  ## Components

  VestiCore consists of three integrated components:

  ### Device (ESP32 Wearable)
  A head-mounted device featuring:
  - Dual IMU sensors for precise orientation tracking
  - Bone conduction audio for feedback without blocking environmental sounds
  - Vibration motor for haptic feedback
  - Configurable feedback modes (continuous, boundary-based, metronome)
  - BLE connectivity for real-time data streaming

  ### App (Flutter)
  A cross-platform companion application (iOS, Android, macOS) providing:
  - Live visual feedback during exercise execution
  - Program management and execution
  - Session data capture and local storage
  - Device configuration and calibration

  ### Server (Node.js)
  A backend service for multi-user deployments:
  - User and role management (Admin, Manager, User)
  - Exercise and program sharing between users
  - Session data synchronization and storage
  - PostgreSQL database with Prisma ORM

  ## License

  This project is licensed under the **GNU General Public License v3.0** (GPL-3.0).

  See [LICENSE](LICENSE) for details.

  ## Status

  This repository is being prepared for open-source release. The full source code, documentation, and contribution guidelines will be added shortly.

  ## Contact

  For questions or collaboration inquiries, please open an issue once the repository is fully published.

  ---

  *VestiCore was developed as part of a bachelor's thesis project at the University of Innsbruck.*
