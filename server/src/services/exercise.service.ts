/**
 * Exercise Service
 *
 * Business logic for Exercise domain operations with versioning support.
 * See docs/vision.md and docs/vision-details.md for architecture details.
 */

import { prisma } from '@/models';
import { Prisma } from '@prisma/client';
import { AppError } from '@/utils/error-handler';
import {
  CreateExerciseInput,
  UpdateExerciseInput,
  ExerciseQueryParams,
  ForkExerciseInput,
  ExerciseResponse,
} from '@/types/exercise.types';

// Prisma Exercise with templateFields included
type ExerciseWithFields = Prisma.ExerciseGetPayload<{
  include: { templateFields: true };
}>;

class ExerciseService {
  /**
   * Create a new exercise with auto-generated exerciseId
   */
  async create(data: CreateExerciseInput): Promise<ExerciseResponse> {
    const {
      name,
      description,
      instructions,
      shortInstructions,
      expectedDuration,
      displayColor,
      showStopButton = true,
      countdownDisplay = 'numeric',
      activity = 'BALANCE',
      stance,
      visibilityMode = 'PRIVATE',
      sharedWithUserIds = [],
      deviceConfig,
      templateFields = [],
      createdBy,
    } = data;

    // Generate new exerciseId (max + 1)
    const maxExerciseId = await prisma.exercise.aggregate({
      _max: { exerciseId: true },
    });
    const newExerciseId = (maxExerciseId._max.exerciseId || 0) + 1;

    const exercise = await prisma.exercise.create({
      data: {
        exerciseId: newExerciseId,
        version: 1,
        name,
        description,
        instructions,
        shortInstructions,
        expectedDuration,
        displayColor,
        showStopButton,
        countdownDisplay,
        activity,
        stance: stance as Prisma.InputJsonValue | undefined,
        visibilityMode,
        sharedWithUserIds,
        deviceConfig: deviceConfig as Prisma.InputJsonValue,
        createdBy,
        templateFields: {
          create: templateFields.map((tf) => ({
            targetField: tf.targetField,
            displayName: tf.displayName,
            description: tf.description,
            defaultValue: tf.defaultValue,
            options: tf.options || [],
          })),
        },
      },
      include: { templateFields: true },
    });

    return this.toResponse(exercise);
  }

  /**
   * Get the latest version of an exercise by exerciseId
   */
  async getLatestVersion(exerciseId: number): Promise<ExerciseResponse> {
    const exercise = await prisma.exercise.findFirst({
      where: { exerciseId },
      orderBy: { version: 'desc' },
      include: { templateFields: true },
    });

    if (!exercise) {
      throw new AppError('Exercise not found', 404);
    }

    return this.toResponse(exercise);
  }

  /**
   * Get a specific version of an exercise
   */
  async getVersion(exerciseId: number, version: number): Promise<ExerciseResponse> {
    const exercise = await prisma.exercise.findUnique({
      where: { exerciseId_version: { exerciseId, version } },
      include: { templateFields: true },
    });

    if (!exercise) {
      throw new AppError('Exercise version not found', 404);
    }

    return this.toResponse(exercise);
  }

  /**
   * Get exercise by database ID
   */
  async getById(id: number): Promise<ExerciseResponse> {
    const exercise = await prisma.exercise.findUnique({
      where: { id },
      include: { templateFields: true },
    });

    if (!exercise) {
      throw new AppError('Exercise not found', 404);
    }

    return this.toResponse(exercise);
  }

  /**
   * List exercises with filtering
   * Note: Without auth system, returns all exercises regardless of visibility
   */
  async list(params: ExerciseQueryParams = {}): Promise<ExerciseResponse[]> {
    const {
      limit = 50,
      offset = 0,
      activity,
      visibilityMode,
      createdBy,
      search,
      includeTemplates = true,
    } = params;

    // Build where clause - get latest version of each exercise
    const where: Prisma.ExerciseWhereInput = {};

    if (activity) {
      where.activity = activity;
    }

    // Handle visibility filtering
    // Only filter by visibilityMode if explicitly requested
    // Without auth system, show all exercises by default
    if (visibilityMode) {
      where.visibilityMode = visibilityMode;
    }

    if (createdBy) {
      where.createdBy = createdBy;
    }

    if (search) {
      where.OR = [
        { name: { contains: search, mode: 'insensitive' } },
        { description: { contains: search, mode: 'insensitive' } },
      ];
    }

    // Get all exercises matching criteria, then filter to latest versions
    const allExercises = await prisma.exercise.findMany({
      where,
      orderBy: [{ exerciseId: 'asc' }, { version: 'desc' }],
      include: { templateFields: true },
    });

    // Filter to get only latest version of each exerciseId
    const latestVersions = new Map<number, typeof allExercises[0]>();
    for (const exercise of allExercises) {
      if (!latestVersions.has(exercise.exerciseId)) {
        latestVersions.set(exercise.exerciseId, exercise);
      }
    }

    let exercises = Array.from(latestVersions.values());

    // Filter out templates if requested
    if (!includeTemplates) {
      exercises = exercises.filter((e) => e.templateFields.length === 0);
    }

    // Apply pagination
    exercises = exercises.slice(offset, offset + limit);

    return exercises.map((e) => this.toResponse(e));
  }

  /**
   * Update an exercise
   * If referenced by sessions, creates new version; otherwise updates in place
   */
  async update(exerciseId: number, data: UpdateExerciseInput): Promise<ExerciseResponse> {
    const currentExercise = await prisma.exercise.findFirst({
      where: { exerciseId },
      orderBy: { version: 'desc' },
      include: { templateFields: true },
    });

    if (!currentExercise) {
      throw new AppError('Exercise not found', 404);
    }

    // Check if current version is referenced by sessions
    const sessionCount = await prisma.session.count({
      where: { exerciseId: currentExercise.exerciseId, exerciseVersion: currentExercise.version },
    });

    const templateFieldsCreate = data.templateFields
      ? data.templateFields.map((tf) => ({
          targetField: tf.targetField,
          displayName: tf.displayName,
          description: tf.description,
          defaultValue: tf.defaultValue,
          options: tf.options || [],
        }))
      : currentExercise.templateFields.map((tf) => ({
          targetField: tf.targetField,
          displayName: tf.displayName,
          description: tf.description,
          defaultValue: tf.defaultValue,
          options: tf.options as string[],
        }));

    if (sessionCount > 0) {
      // Create new version to preserve research data integrity
      const newVersion = await prisma.exercise.create({
        data: {
          exerciseId: currentExercise.exerciseId,
          version: currentExercise.version + 1,
          name: data.name ?? currentExercise.name,
          description: data.description !== undefined ? data.description : currentExercise.description,
          instructions: data.instructions !== undefined ? data.instructions : currentExercise.instructions,
          shortInstructions: data.shortInstructions !== undefined ? data.shortInstructions : currentExercise.shortInstructions,
          expectedDuration: data.expectedDuration !== undefined ? data.expectedDuration : currentExercise.expectedDuration,
          displayColor: data.displayColor !== undefined ? data.displayColor : currentExercise.displayColor,
          showStopButton: data.showStopButton !== undefined ? data.showStopButton : currentExercise.showStopButton,
          countdownDisplay: data.countdownDisplay !== undefined ? data.countdownDisplay : currentExercise.countdownDisplay,
          activity: data.activity ?? currentExercise.activity,
          stance: (data.stance ?? currentExercise.stance) as Prisma.InputJsonValue | undefined,
          visibilityMode: data.visibilityMode ?? currentExercise.visibilityMode,
          sharedWithUserIds: data.sharedWithUserIds ?? currentExercise.sharedWithUserIds,
          deviceConfig: (data.deviceConfig ?? currentExercise.deviceConfig) as Prisma.InputJsonValue,
          createdBy: currentExercise.createdBy,
          templateFields: { create: templateFieldsCreate },
        },
        include: { templateFields: true },
      });

      return this.toResponse(newVersion);
    }

    // No sessions reference this version — update in place
    if (data.templateFields !== undefined) {
      await prisma.exerciseTemplateField.deleteMany({
        where: { exerciseId: currentExercise.id },
      });
    }

    const updated = await prisma.exercise.update({
      where: { id: currentExercise.id },
      data: {
        name: data.name,
        description: data.description,
        instructions: data.instructions,
        shortInstructions: data.shortInstructions,
        expectedDuration: data.expectedDuration,
        displayColor: data.displayColor,
        showStopButton: data.showStopButton,
        countdownDisplay: data.countdownDisplay,
        activity: data.activity,
        stance: data.stance as Prisma.InputJsonValue | undefined,
        visibilityMode: data.visibilityMode,
        sharedWithUserIds: data.sharedWithUserIds,
        deviceConfig: data.deviceConfig as Prisma.InputJsonValue | undefined,
        templateFields: data.templateFields
          ? {
              create: data.templateFields.map((tf) => ({
                targetField: tf.targetField,
                displayName: tf.displayName,
                description: tf.description,
                defaultValue: tf.defaultValue,
                options: tf.options || [],
              })),
            }
          : undefined,
      },
      include: { templateFields: true },
    });

    return this.toResponse(updated);
  }

  /**
   * Delete an exercise (all versions)
   * Fails if any version is referenced by sessions
   */
  async delete(exerciseId: number): Promise<void> {
    const referencedSessions = await prisma.session.count({
      where: { exerciseId },
    });

    if (referencedSessions > 0) {
      throw new AppError('Cannot delete exercise: referenced by existing sessions', 409);
    }

    const deleted = await prisma.exercise.deleteMany({
      where: { exerciseId },
    });

    if (deleted.count === 0) {
      throw new AppError('Exercise not found', 404);
    }
  }

  /**
   * Fork an exercise (create copy with new exerciseId)
   */
  async fork(exerciseId: number, input: ForkExerciseInput = {}): Promise<ExerciseResponse> {
    const source = await prisma.exercise.findFirst({
      where: { exerciseId },
      orderBy: { version: 'desc' },
      include: { templateFields: true },
    });

    if (!source) {
      throw new AppError('Exercise not found', 404);
    }

    // Generate new exerciseId
    const maxExerciseId = await prisma.exercise.aggregate({
      _max: { exerciseId: true },
    });
    const newExerciseId = (maxExerciseId._max.exerciseId || 0) + 1;

    const forked = await prisma.exercise.create({
      data: {
        exerciseId: newExerciseId,
        version: 1,
        name: input.newName || `${source.name} (Fork)`,
        description: source.description,
        instructions: source.instructions,
        shortInstructions: source.shortInstructions,
        expectedDuration: source.expectedDuration,
        displayColor: source.displayColor,
        showStopButton: source.showStopButton,
        countdownDisplay: source.countdownDisplay,
        activity: source.activity,
        stance: source.stance as Prisma.InputJsonValue | undefined,
        visibilityMode: 'PRIVATE', // Forked exercises start as private
        sharedWithUserIds: [],
        deviceConfig: source.deviceConfig as Prisma.InputJsonValue,
        createdBy: input.newCreatedBy,
        forkedFromExerciseId: source.exerciseId,
        forkedFromVersion: source.version,
        templateFields: {
          create: source.templateFields.map((tf) => ({
            targetField: tf.targetField,
            displayName: tf.displayName,
            description: tf.description,
            defaultValue: tf.defaultValue,
            options: tf.options,
          })),
        },
      },
      include: { templateFields: true },
    });

    return this.toResponse(forked);
  }

  /**
   * Update visibility settings
   */
  async updateSharing(
    exerciseId: number,
    visibilityMode: 'PUBLIC' | 'PRIVATE' | 'SHARED' | 'SHARED_CREATOR_USERS',
    sharedWithUserIds?: number[]
  ): Promise<ExerciseResponse> {
    const exercise = await prisma.exercise.findFirst({
      where: { exerciseId },
      orderBy: { version: 'desc' },
    });

    if (!exercise) {
      throw new AppError('Exercise not found', 404);
    }

    const updated = await prisma.exercise.update({
      where: { id: exercise.id },
      data: {
        visibilityMode,
        sharedWithUserIds: visibilityMode === 'SHARED' ? sharedWithUserIds || [] : [],
      },
      include: { templateFields: true },
    });

    return this.toResponse(updated);
  }

  /**
   * Get all versions of an exercise
   */
  async getVersionHistory(exerciseId: number): Promise<ExerciseResponse[]> {
    const exercises = await prisma.exercise.findMany({
      where: { exerciseId },
      orderBy: { version: 'desc' },
      include: { templateFields: true },
    });

    if (exercises.length === 0) {
      throw new AppError('Exercise not found', 404);
    }

    return exercises.map((e) => this.toResponse(e));
  }

  /**
   * Convert Prisma model to response type
   */
  private toResponse(exercise: ExerciseWithFields): ExerciseResponse {
    return {
      id: exercise.id,
      exerciseId: exercise.exerciseId,
      version: exercise.version,
      name: exercise.name,
      description: exercise.description,
      instructions: exercise.instructions,
      shortInstructions: exercise.shortInstructions,
      expectedDuration: exercise.expectedDuration,
      displayColor: exercise.displayColor,
      showStopButton: exercise.showStopButton,
      countdownDisplay: exercise.countdownDisplay,
      activity: exercise.activity,
      stance: exercise.stance as Record<string, unknown> | null,
      visibilityMode: exercise.visibilityMode,
      sharedWithUserIds: exercise.sharedWithUserIds,
      deviceConfig: exercise.deviceConfig as Record<string, unknown>,
      templateFields: exercise.templateFields || [],
      createdBy: exercise.createdBy,
      createdAt: exercise.createdAt,
      updatedAt: exercise.updatedAt,
      forkedFromExerciseId: exercise.forkedFromExerciseId,
      forkedFromVersion: exercise.forkedFromVersion,
      isTemplate: (exercise.templateFields?.length || 0) > 0,
    };
  }
}

export const exerciseService = new ExerciseService();
export default exerciseService;
