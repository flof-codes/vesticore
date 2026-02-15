/**
 * Session Types
 *
 * TypeScript interfaces aligned with the Flutter app's Session structure
 * and the class-diagram.md domain model.
 */

// ============================================================================
// Enums (re-exported from Prisma to keep API types aligned)
// ============================================================================

import {
  BaseStanceType,
  GroundCondition,
  HandsCondition,
  EyesCondition,
} from '@prisma/client';

export { BaseStanceType, GroundCondition, HandsCondition, EyesCondition };

// ============================================================================
// Value Objects
// ============================================================================

/**
 * Orientation data (for homePosition)
 */
export interface Orientation {
  pitch: number;
  roll: number;
  yaw: number;
}

/**
 * Device hardware/firmware information
 */
export interface DeviceInfo {
  firmwareVersion: string;
  hardwareVersion: string;
  deviceId?: string;
}

/**
 * Stance configuration
 */
export interface Stance {
  base: BaseStanceType;
  ground: GroundCondition;
  hands: HandsCondition;
  eyes: EyesCondition;
}

// ============================================================================
// Sensor Data Types
// ============================================================================

/**
 * Orientation sample data point
 * Represents a single measurement of device orientation
 */
export interface OrientationSample {
  timestamp: number;  // milliseconds since recording start
  pitch: number;      // degrees
  roll: number;       // degrees
  yaw: number;        // degrees
}

/**
 * Deadzone threshold sample
 * Records changes to deadzone thresholds during an exercise
 */
export interface DeadzoneSample {
  timestamp: number;      // milliseconds since recording start
  pitchThreshold: number; // degrees
  rollThreshold: number;  // degrees
}

/**
 * Home position offset sample
 * Records changes to home position offsets during an exercise
 */
export interface HomePositionSample {
  timestamp: number;       // milliseconds since recording start
  pitchOffset: number;     // degrees
  rollOffset: number;      // degrees
  yawOffset: number;       // degrees
  movePitchOffset?: number; // movement offset (degrees)
  moveRollOffset?: number;  // movement offset (degrees)
  moveYawOffset?: number;   // movement offset (degrees)
}

/**
 * Mode transition event
 * Records transitions between exercise modes
 */
export interface ModeTransition {
  fromMode: number;     // mode index
  toMode: number;       // mode index
  sampleIndex: number;  // index in samples array where transition occurred
  timestamp: number;    // milliseconds since recording start
  reason: string;       // e.g., 'duration', 'user', 'stability'
}

/**
 * Console message from device
 */
export interface ConsoleMessage {
  timestamp: number;
  message: string;
}

// ============================================================================
// Session Types (New - aligned with class-diagram.md)
// ============================================================================

/**
 * Full exercise object returned in session responses
 * Contains all fields needed by Flutter's Exercise.fromJson()
 */
export interface ExerciseInSession {
  exerciseId: number;
  version: number;
  name: string;
  description?: string | null;
  instructions?: string | null;
  shortInstructions?: string | null;
  expectedDuration?: string | null;
  displayColor?: string | null;
  showStopButton: boolean;
  countdownDisplay: string;
  activity: string;
  stance?: Record<string, unknown> | null;
  visibilityMode: string;
  sharedWithUserIds?: number[];
  deviceConfig: Record<string, unknown>;
  templateFields?: Array<{
    id: number;
    targetField: string;
    displayName?: string | null;
    description?: string | null;
    defaultValue?: string | null;
    options?: string[];
  }>;
  createdBy?: string | null;
  createdAt: string;
  updatedAt: string;
  forkedFromExerciseId?: number | null;
  forkedFromVersion?: number | null;
}

/**
 * What Flutter sends when creating a session (API request)
 */
export interface SessionCreateRequest {
  id: string;  // Flutter's Session.id becomes sessionId

  // Timing
  recordingStartTime: string;  // ISO timestamp
  recordingEndTime: string;    // ISO timestamp
  actualDurationMs: number;

  // Home position
  homePosition: Orientation;

  // Device info
  deviceInfo: DeviceInfo;

  // Exercise reference (optional - FK lookup)
  exercise?: {
    exerciseId: number;
    version: number;
  };

  // Stance (optional)
  stance?: Stance;

  // Config snapshot (stays as JSON)
  executedConfig: Record<string, unknown>;  // ExerciseConfig JSON blob
  templateValues?: Record<string, string>;

  // Sensor data (written to CSV files)
  orientation: OrientationSample[];
  deadzone: DeadzoneSample[];
  homePositionHistory: HomePositionSample[];
  modeTransitions: ModeTransition[];
  consoleLog: ConsoleMessage[];
}

/**
 * Session response - includes all data (same structure as create)
 * Used for both create responses and get requests
 */
export interface SessionResponse {
  id: string;         // DB-generated ID
  sessionId: string;  // Flutter's Session.id

  // Timing
  recordingStartTime: Date;
  recordingEndTime: Date;
  actualDurationMs: number;

  // Home position
  homePosition: Orientation;

  // Device info
  deviceInfo: DeviceInfo;

  // Full exercise object (when loaded from DB with relation)
  exercise?: ExerciseInSession;

  // Stance (optional)
  stance?: Stance;

  // Config snapshot
  executedConfig: Record<string, unknown>;  // ExerciseConfig JSON blob
  templateValues?: Record<string, string>;

  // Sensor data (read from CSV files)
  orientation: OrientationSample[];
  deadzone: DeadzoneSample[];
  homePositionHistory: HomePositionSample[];
  modeTransitions: ModeTransition[];
  consoleLog: ConsoleMessage[];

  // Metadata
  createdAt: Date;
}

