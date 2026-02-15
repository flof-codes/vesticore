import {
  Session as PrismaSession,
  Exercise as PrismaExercise,
  ExerciseTemplateField as PrismaTemplateField,
  Prisma,
} from '@prisma/client';
import { prisma } from '@/models';
import { AppError } from '@/utils/error-handler';
import { writeGenericCsvFile, CsvHeader } from '@/utils/csv-writer';
import {
  SessionCreateRequest,
  SessionResponse,
  ExerciseInSession,
  OrientationSample,
  DeadzoneSample,
  HomePositionSample,
  ModeTransition,
  ConsoleMessage,
  BaseStanceType,
  GroundCondition,
  HandsCondition,
  EyesCondition,
} from '@/types/session.types';

// Type for session with exercise relation loaded
type SessionWithExercise = PrismaSession & {
  exercise: (PrismaExercise & { templateFields: PrismaTemplateField[] }) | null;
};
import path from 'path';
import fs from 'fs/promises';


/** Resolve a path within a base directory, rejecting traversal attempts */
function safePath(baseDir: string, ...segments: string[]): string {
  const resolved = path.resolve(baseDir, ...segments);
  if (!resolved.startsWith(path.resolve(baseDir) + path.sep) && resolved !== path.resolve(baseDir)) {
    throw new AppError('Invalid path', 400);
  }
  return resolved;
}

class SessionService {
  private readonly dataDir = path.join(process.cwd(), 'data');
  private prisma = prisma;

  /**
   * Create a new session with the class-diagram aligned structure
   * Returns full session data including sensor data
   */
  async createSession(data: SessionCreateRequest): Promise<SessionResponse> {
    let sessionFolderPath: string | null = null;

    try {
      const sessionId = data.id;

      // Create session folder structure (with path traversal protection)
      const sessionsDir = path.join(this.dataDir, 'sessions');
      sessionFolderPath = safePath(sessionsDir, sessionId);

      await fs.mkdir(sessionFolderPath, { recursive: true });

      // Write CSV files for sensor data
      await this.writeSessionCsvFiles(sessionFolderPath, data);

      // Store in database with properly typed columns
      const session = await this.prisma.session.create({
        data: {
          sessionId,

          // Timing
          recordingStartTime: new Date(data.recordingStartTime),
          recordingEndTime: new Date(data.recordingEndTime),
          actualDurationMs: data.actualDurationMs,

          // Home position (decomposed)
          homePitch: data.homePosition.pitch,
          homeRoll: data.homePosition.roll,
          homeYaw: data.homePosition.yaw,

          // Device info (decomposed)
          firmwareVersion: data.deviceInfo.firmwareVersion,
          hardwareVersion: data.deviceInfo.hardwareVersion,
          deviceId: data.deviceInfo.deviceId,

          // Exercise FK (if provided)
          exerciseId: data.exercise?.exerciseId,
          exerciseVersion: data.exercise?.version,

          // Stance (decomposed enums)
          stanceBase: data.stance?.base ?? null,
          stanceGround: data.stance?.ground ?? null,
          stanceHands: data.stance?.hands ?? null,
          stanceEyes: data.stance?.eyes ?? null,

          // JSON fields
          executedConfig: data.executedConfig as Prisma.InputJsonValue,
          templateValues: data.templateValues ?? undefined,

          // File path (relative)
          sessionFolderPath: `sessions/${sessionId}`,
        },
      });

      // Return full response including sensor data
      return this.mapToFullResponse(session, data);
    } catch (error: unknown) {
      // Clean up partial writes on error
      if (sessionFolderPath) {
        try {
          await fs.rm(sessionFolderPath, { recursive: true, force: true });
        } catch (cleanupError) {
          console.warn('Failed to cleanup session folder on error:', cleanupError);
        }
      }

      console.error('Error creating session:', error);
      throw new AppError(`Failed to create session: ${error instanceof Error ? error.message : 'Unknown error'}`, 500);
    }
  }

  /**
   * Get session by ID - returns full session with all data
   */
  async getSession(sessionId: string): Promise<SessionResponse | null> {
    try {
      const session = await this.prisma.session.findUnique({
        where: { sessionId },
        include: {
          exercise: {
            include: {
              templateFields: true,
            },
          },
        },
      });

      if (!session) {
        return null;
      }

      // Read sensor data from CSV files
      const absoluteFolderPath = path.join(this.dataDir, session.sessionFolderPath);
      const sensorData = await this.readSensorDataFromCsv(absoluteFolderPath);

      return this.mapToFullResponse(session, sensorData);
    } catch (error: unknown) {
      console.error('Error getting session:', error);
      throw new AppError(`Failed to get session: ${error instanceof Error ? error.message : 'Unknown error'}`, 500);
    }
  }

  /**
   * Get all sessions - returns full data for each session
   */
  async getAll(options: { limit?: number; offset?: number } = {}): Promise<SessionResponse[]> {
    const { limit = 100, offset = 0 } = options;

    try {
      const sessions = await this.prisma.session.findMany({
        orderBy: { createdAt: 'desc' },
        take: limit,
        skip: offset,
        include: {
          exercise: {
            include: {
              templateFields: true,
            },
          },
        },
      });

      // Load sensor data for each session
      const results: SessionResponse[] = [];
      for (const session of sessions) {
        const absoluteFolderPath = path.join(this.dataDir, session.sessionFolderPath);
        const sensorData = await this.readSensorDataFromCsv(absoluteFolderPath);
        results.push(this.mapToFullResponse(session, sensorData));
      }

      return results;
    } catch (error: unknown) {
      console.error('Error getting all sessions:', error);
      throw new AppError(`Failed to get sessions: ${error instanceof Error ? error.message : 'Unknown error'}`, 500);
    }
  }

  /**
   * Delete a session and its CSV files
   */
  async delete(sessionId: string): Promise<void> {
    try {
      const session = await this.prisma.session.findUnique({
        where: { sessionId },
      });

      if (!session) {
        throw new AppError('Session not found', 404);
      }

      // Delete session folder and all CSV files
      const absoluteFolderPath = path.join(this.dataDir, session.sessionFolderPath);
      try {
        await fs.rm(absoluteFolderPath, { recursive: true, force: true });
      } catch (fileError) {
        console.warn(`Could not delete session folder: ${absoluteFolderPath}`, fileError);
      }

      // Delete database record
      await this.prisma.session.delete({
        where: { sessionId },
      });
    } catch (error: unknown) {
      if (error instanceof AppError) {
        throw error;
      }
      console.error('Error deleting session:', error);
      throw new AppError(`Failed to delete session: ${error instanceof Error ? error.message : 'Unknown error'}`, 500);
    }
  }

  // ============================================================================
  // CSV Access Methods
  // ============================================================================

  async getOrientationCsv(sessionId: string): Promise<string> {
    return this.getCsvFile(sessionId, 'orientation.csv');
  }

  async getDeadzoneCsv(sessionId: string): Promise<string> {
    return this.getCsvFile(sessionId, 'deadzone.csv');
  }

  async getHomePositionCsv(sessionId: string): Promise<string> {
    return this.getCsvFile(sessionId, 'home_position.csv');
  }

  async getModeTransitionsCsv(sessionId: string): Promise<string> {
    return this.getCsvFile(sessionId, 'mode_transitions.csv');
  }

  async getConsoleCsv(sessionId: string): Promise<string> {
    return this.getCsvFile(sessionId, 'console.csv');
  }

  private async getCsvFile(sessionId: string, fileName: string): Promise<string> {
    try {
      const session = await this.prisma.session.findUnique({
        where: { sessionId },
      });

      if (!session) {
        throw new AppError('Session not found', 404);
      }

      const filePath = safePath(this.dataDir, session.sessionFolderPath, fileName);

      try {
        return await fs.readFile(filePath, 'utf-8');
      } catch {
        throw new AppError(`CSV file not found: ${fileName}`, 404);
      }
    } catch (error: unknown) {
      if (error instanceof AppError) {
        throw error;
      }
      console.error(`Error getting CSV file ${fileName}:`, error);
      throw new AppError(`Failed to get CSV file: ${error instanceof Error ? error.message : 'Unknown error'}`, 500);
    }
  }

  // ============================================================================
  // Helper Methods
  // ============================================================================

  /**
   * Map Prisma Session + sensor data to full SessionResponse
   * Accepts session with or without exercise relation loaded
   */
  private mapToFullResponse(
    session: PrismaSession | SessionWithExercise,
    sensorData: SensorData
  ): SessionResponse {
    // Map exercise to full object if relation is loaded
    let exercise: ExerciseInSession | undefined;

    // Check if this is a SessionWithExercise (has exercise relation loaded)
    const sessionWithExercise = session as SessionWithExercise;
    if (sessionWithExercise.exercise) {
      const ex = sessionWithExercise.exercise;
      exercise = {
        exerciseId: ex.exerciseId,
        version: ex.version,
        name: ex.name,
        description: ex.description,
        instructions: ex.instructions,
        shortInstructions: ex.shortInstructions,
        expectedDuration: ex.expectedDuration,
        displayColor: ex.displayColor,
        showStopButton: ex.showStopButton,
        countdownDisplay: ex.countdownDisplay,
        activity: ex.activity,
        stance: ex.stance as Record<string, unknown> | null,
        visibilityMode: ex.visibilityMode,
        sharedWithUserIds: ex.sharedWithUserIds,
        deviceConfig: ex.deviceConfig as Record<string, unknown>,
        templateFields: ex.templateFields.map((tf) => ({
          id: tf.id,
          targetField: tf.targetField,
          displayName: tf.displayName,
          description: tf.description,
          defaultValue: tf.defaultValue,
          options: tf.options,
        })),
        createdBy: ex.createdBy,
        createdAt: ex.createdAt.toISOString(),
        updatedAt: ex.updatedAt.toISOString(),
        forkedFromExerciseId: ex.forkedFromExerciseId,
        forkedFromVersion: ex.forkedFromVersion,
      };
    }

    return {
      id: session.id,
      sessionId: session.sessionId,
      recordingStartTime: session.recordingStartTime,
      recordingEndTime: session.recordingEndTime,
      actualDurationMs: session.actualDurationMs,
      homePosition: {
        pitch: session.homePitch,
        roll: session.homeRoll,
        yaw: session.homeYaw,
      },
      deviceInfo: {
        firmwareVersion: session.firmwareVersion,
        hardwareVersion: session.hardwareVersion,
        deviceId: session.deviceId ?? undefined,
      },
      exercise,
      stance: session.stanceBase
        ? {
            base: session.stanceBase as BaseStanceType,
            ground: session.stanceGround as GroundCondition,
            hands: session.stanceHands as HandsCondition,
            eyes: session.stanceEyes as EyesCondition,
          }
        : undefined,
      executedConfig: session.executedConfig as Record<string, unknown>,
      templateValues: (session.templateValues as Record<string, string>) ?? undefined,
      orientation: sensorData.orientation,
      deadzone: sensorData.deadzone,
      homePositionHistory: sensorData.homePositionHistory,
      modeTransitions: sensorData.modeTransitions,
      consoleLog: sensorData.consoleLog,
      createdAt: session.createdAt,
    };
  }

  /**
   * Read all sensor data from CSV files in session folder
   */
  private async readSensorDataFromCsv(folderPath: string): Promise<SensorData> {
    const orientation = await this.readOptionalCsv(
      folderPath,
      'orientation.csv',
      this.parseOrientationCsv.bind(this)
    );
    const deadzone = await this.readOptionalCsv(
      folderPath,
      'deadzone.csv',
      this.parseDeadzoneCsv.bind(this)
    );
    const homePositionHistory = await this.readOptionalCsv(
      folderPath,
      'home_position.csv',
      this.parseHomePositionCsv.bind(this)
    );
    const modeTransitions = await this.readOptionalCsv(
      folderPath,
      'mode_transitions.csv',
      this.parseModeTransitionsCsv.bind(this)
    );
    const consoleLog = await this.readOptionalCsv(
      folderPath,
      'console.csv',
      this.parseConsoleCsv.bind(this)
    );

    return {
      orientation: orientation || [],
      deadzone: deadzone || [],
      homePositionHistory: homePositionHistory || [],
      modeTransitions: modeTransitions || [],
      consoleLog: consoleLog || [],
    };
  }

  /**
   * Write CSV files for session data
   */
  private async writeSessionCsvFiles(
    sessionFolderPath: string,
    data: SessionCreateRequest
  ): Promise<void> {
    const promises: Promise<void>[] = [];

    // Always write orientation.csv (required)
    if (data.orientation && data.orientation.length > 0) {
      promises.push(this.writeOrientationCsv(sessionFolderPath, data.orientation));
    } else {
      throw new AppError('Orientation samples are required but empty or missing', 400);
    }

    // Write optional CSV files
    if (data.deadzone && data.deadzone.length > 0) {
      promises.push(this.writeDeadzoneCsv(sessionFolderPath, data.deadzone));
    }

    if (data.homePositionHistory && data.homePositionHistory.length > 0) {
      promises.push(this.writeHomePositionCsv(sessionFolderPath, data.homePositionHistory));
    }

    if (data.modeTransitions && data.modeTransitions.length > 0) {
      promises.push(this.writeModeTransitionsCsv(sessionFolderPath, data.modeTransitions));
    }

    if (data.consoleLog && data.consoleLog.length > 0) {
      promises.push(this.writeConsoleLogCsv(sessionFolderPath, data.consoleLog));
    }

    await Promise.all(promises);
  }

  private async writeOrientationCsv(
    sessionFolderPath: string,
    samples: OrientationSample[]
  ): Promise<void> {
    const headers: CsvHeader[] = [
      { id: 'timestamp_ms', title: 'timestamp_ms' },
      { id: 'pitch_deg', title: 'pitch_deg' },
      { id: 'roll_deg', title: 'roll_deg' },
      { id: 'yaw_deg', title: 'yaw_deg' },
    ];

    const csvData = samples.map((sample) => ({
      timestamp_ms: sample.timestamp,
      pitch_deg: sample.pitch,
      roll_deg: sample.roll,
      yaw_deg: sample.yaw,
    }));

    const filePath = path.join(sessionFolderPath, 'orientation.csv');
    await writeGenericCsvFile(filePath, csvData, headers);
  }

  private async writeDeadzoneCsv(
    sessionFolderPath: string,
    samples: DeadzoneSample[]
  ): Promise<void> {
    const headers: CsvHeader[] = [
      { id: 'timestamp_ms', title: 'timestamp_ms' },
      { id: 'pitch_threshold', title: 'pitch_threshold' },
      { id: 'roll_threshold', title: 'roll_threshold' },
    ];

    const csvData = samples.map((sample) => ({
      timestamp_ms: sample.timestamp,
      pitch_threshold: sample.pitchThreshold,
      roll_threshold: sample.rollThreshold,
    }));

    const filePath = path.join(sessionFolderPath, 'deadzone.csv');
    await writeGenericCsvFile(filePath, csvData, headers);
  }

  private async writeHomePositionCsv(
    sessionFolderPath: string,
    samples: HomePositionSample[]
  ): Promise<void> {
    const headers: CsvHeader[] = [
      { id: 'timestamp_ms', title: 'timestamp_ms' },
      { id: 'pitch_offset', title: 'pitch_offset' },
      { id: 'roll_offset', title: 'roll_offset' },
      { id: 'yaw_offset', title: 'yaw_offset' },
      { id: 'move_pitch_offset', title: 'move_pitch_offset' },
      { id: 'move_roll_offset', title: 'move_roll_offset' },
      { id: 'move_yaw_offset', title: 'move_yaw_offset' },
    ];

    const csvData = samples.map((sample) => ({
      timestamp_ms: sample.timestamp,
      pitch_offset: sample.pitchOffset,
      roll_offset: sample.rollOffset,
      yaw_offset: sample.yawOffset,
      move_pitch_offset: sample.movePitchOffset ?? 0,
      move_roll_offset: sample.moveRollOffset ?? 0,
      move_yaw_offset: sample.moveYawOffset ?? 0,
    }));

    const filePath = path.join(sessionFolderPath, 'home_position.csv');
    await writeGenericCsvFile(filePath, csvData, headers);
  }

  private async writeModeTransitionsCsv(
    sessionFolderPath: string,
    transitions: ModeTransition[]
  ): Promise<void> {
    const headers: CsvHeader[] = [
      { id: 'timestamp_ms', title: 'timestamp_ms' },
      { id: 'from_mode', title: 'from_mode' },
      { id: 'to_mode', title: 'to_mode' },
      { id: 'sample_index', title: 'sample_index' },
      { id: 'reason', title: 'reason' },
    ];

    const sortedTransitions = [...transitions].sort((a, b) => a.fromMode - b.fromMode);

    const csvData = sortedTransitions.map((transition) => ({
      timestamp_ms: transition.timestamp,
      from_mode: transition.fromMode,
      to_mode: transition.toMode,
      sample_index: transition.sampleIndex,
      reason: transition.reason,
    }));

    const filePath = path.join(sessionFolderPath, 'mode_transitions.csv');
    await writeGenericCsvFile(filePath, csvData, headers);
  }

  private async writeConsoleLogCsv(
    sessionFolderPath: string,
    messages: ConsoleMessage[]
  ): Promise<void> {
    const headers: CsvHeader[] = [
      { id: 'timestamp_ms', title: 'timestamp_ms' },
      { id: 'message', title: 'message' },
    ];

    const csvData = messages.map((msg) => ({
      timestamp_ms: msg.timestamp,
      message: msg.message,
    }));

    const filePath = path.join(sessionFolderPath, 'console.csv');
    await writeGenericCsvFile(filePath, csvData, headers);
  }

  private async readOptionalCsv<T>(
    folderPath: string,
    fileName: string,
    parser: (csvData: string) => T[]
  ): Promise<T[] | undefined> {
    try {
      const filePath = path.join(folderPath, fileName);
      const csvData = await fs.readFile(filePath, 'utf-8');
      return parser(csvData);
    } catch {
      return undefined;
    }
  }

  // ============================================================================
  // CSV Parsers
  // ============================================================================

  private parseOrientationCsv(csvData: string): OrientationSample[] {
    const lines = csvData.trim().split('\n');
    const samples: OrientationSample[] = [];
    const startIndex = lines[0]?.includes('timestamp') ? 1 : 0;

    for (let i = startIndex; i < lines.length; i++) {
      const line = lines[i]?.trim();
      if (!line) continue;

      const parts = line.split(',');
      if (parts.length >= 4) {
        const timestamp = parseInt(parts[0]!);
        const pitch = parseFloat(parts[1]!);
        const roll = parseFloat(parts[2]!);
        const yaw = parseFloat(parts[3]!);

        if (!isNaN(timestamp) && !isNaN(pitch) && !isNaN(roll) && !isNaN(yaw)) {
          samples.push({ timestamp, pitch, roll, yaw });
        }
      }
    }

    return samples;
  }

  private parseDeadzoneCsv(csvData: string): DeadzoneSample[] {
    const lines = csvData.trim().split('\n');
    const samples: DeadzoneSample[] = [];
    const startIndex = lines[0]?.includes('timestamp') ? 1 : 0;

    for (let i = startIndex; i < lines.length; i++) {
      const line = lines[i]?.trim();
      if (!line) continue;

      const parts = line.split(',');
      if (parts.length >= 3) {
        const timestamp = parseInt(parts[0]!);
        const pitchThreshold = parseFloat(parts[1]!);
        const rollThreshold = parseFloat(parts[2]!);

        if (!isNaN(timestamp) && !isNaN(pitchThreshold) && !isNaN(rollThreshold)) {
          samples.push({ timestamp, pitchThreshold, rollThreshold });
        }
      }
    }

    return samples;
  }

  private parseHomePositionCsv(csvData: string): HomePositionSample[] {
    const lines = csvData.trim().split('\n');
    const samples: HomePositionSample[] = [];
    const startIndex = lines[0]?.includes('timestamp') ? 1 : 0;

    for (let i = startIndex; i < lines.length; i++) {
      const line = lines[i]?.trim();
      if (!line) continue;

      const parts = line.split(',');
      if (parts.length >= 4) {
        const timestamp = parseInt(parts[0]!);
        const pitchOffset = parseFloat(parts[1]!);
        const rollOffset = parseFloat(parts[2]!);
        const yawOffset = parseFloat(parts[3]!);

        if (!isNaN(timestamp) && !isNaN(pitchOffset) && !isNaN(rollOffset) && !isNaN(yawOffset)) {
          samples.push({
            timestamp,
            pitchOffset,
            rollOffset,
            yawOffset,
            movePitchOffset: parts[4] ? parseFloat(parts[4]) : undefined,
            moveRollOffset: parts[5] ? parseFloat(parts[5]) : undefined,
            moveYawOffset: parts[6] ? parseFloat(parts[6]) : undefined,
          });
        }
      }
    }

    return samples;
  }

  private parseModeTransitionsCsv(csvData: string): ModeTransition[] {
    const lines = csvData.trim().split('\n');
    const transitions: ModeTransition[] = [];
    const startIndex = lines[0]?.includes('timestamp') ? 1 : 0;

    for (let i = startIndex; i < lines.length; i++) {
      const line = lines[i]?.trim();
      if (!line) continue;

      const parts = line.split(',');
      if (parts.length >= 5) {
        const timestamp = parseInt(parts[0]!);
        const fromMode = parseInt(parts[1]!);
        const toMode = parseInt(parts[2]!);
        const sampleIndex = parseInt(parts[3]!);
        const reason = parts[4]!.trim();

        if (
          !isNaN(timestamp) &&
          !isNaN(fromMode) &&
          !isNaN(toMode) &&
          !isNaN(sampleIndex) &&
          reason
        ) {
          transitions.push({ timestamp, fromMode, toMode, sampleIndex, reason });
        }
      }
    }

    return transitions;
  }

  private parseConsoleCsv(csvData: string): ConsoleMessage[] {
    const lines = csvData.trim().split('\n');
    const messages: ConsoleMessage[] = [];
    const startIndex = lines[0]?.includes('timestamp') ? 1 : 0;

    for (let i = startIndex; i < lines.length; i++) {
      const line = lines[i]?.trim();
      if (!line) continue;

      const parts = line.split(',');
      if (parts.length >= 2) {
        const timestamp = parseInt(parts[0]!);
        const message = parts.slice(1).join(',').trim();

        if (!isNaN(timestamp) && message) {
          messages.push({ timestamp, message });
        }
      }
    }

    return messages;
  }
}

/**
 * Internal type for sensor data read from CSV files
 */
interface SensorData {
  orientation: OrientationSample[];
  deadzone: DeadzoneSample[];
  homePositionHistory: HomePositionSample[];
  modeTransitions: ModeTransition[];
  consoleLog: ConsoleMessage[];
}

export { SessionService };
export const sessionService = new SessionService();
