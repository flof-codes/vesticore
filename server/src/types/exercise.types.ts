/**
 * Exercise Types
 *
 * TypeScript types for the Exercise domain model.
 * See docs/vision.md and docs/class-diagram.md for architecture details.
 */

// Enums matching Prisma schema
export type ActivityType = 'BALANCE' | 'WALK' | 'STABILIZATION_JUMP';
export type VisibilityMode = 'PUBLIC' | 'PRIVATE' | 'SHARED' | 'SHARED_CREATOR_USERS';

// Template field structure
// targetField is the unique identifier per exercise
// See docs/class-diagram.md for field path syntax examples
export interface ExerciseTemplateFieldInput {
  targetField: string;
  displayName?: string;
  description?: string;
  defaultValue?: string;
  options?: string[];
}

// Create exercise input
export interface CreateExerciseInput {
  name: string;
  description?: string;
  instructions?: string;
  shortInstructions?: string;
  expectedDuration?: string;
  displayColor?: string;
  showStopButton?: boolean;
  countdownDisplay?: string;
  activity?: ActivityType;
  stance?: Record<string, unknown>;
  visibilityMode?: VisibilityMode;
  sharedWithUserIds?: number[];
  deviceConfig: Record<string, unknown>;
  templateFields?: ExerciseTemplateFieldInput[];
  createdBy?: string;
}

// Update exercise input
export interface UpdateExerciseInput {
  name?: string;
  description?: string;
  instructions?: string;
  shortInstructions?: string;
  expectedDuration?: string;
  displayColor?: string;
  showStopButton?: boolean;
  countdownDisplay?: string;
  activity?: ActivityType;
  stance?: Record<string, unknown>;
  visibilityMode?: VisibilityMode;
  sharedWithUserIds?: number[];
  deviceConfig?: Record<string, unknown>;
  templateFields?: ExerciseTemplateFieldInput[];
}

// Query parameters for listing exercises
export interface ExerciseQueryParams {
  limit?: number;
  offset?: number;
  activity?: ActivityType;
  visibilityMode?: VisibilityMode;
  createdBy?: string;
  search?: string;
  includeTemplates?: boolean;
}

// Fork exercise input
export interface ForkExerciseInput {
  newName?: string;
  newCreatedBy?: string;
}

// Exercise response (matches Prisma model structure)
export interface ExerciseResponse {
  id: number;
  exerciseId: number;
  version: number;
  name: string;
  description: string | null;
  instructions: string | null;
  shortInstructions: string | null;
  expectedDuration: string | null;
  displayColor: string | null;
  showStopButton: boolean;
  countdownDisplay: string;
  activity: ActivityType;
  stance: Record<string, unknown> | null;
  visibilityMode: VisibilityMode;
  sharedWithUserIds: number[];
  deviceConfig: Record<string, unknown>;
  templateFields: ExerciseTemplateFieldResponse[];
  createdBy: string | null;
  createdAt: Date;
  updatedAt: Date;
  forkedFromExerciseId: number | null;
  forkedFromVersion: number | null;
  isTemplate: boolean;
}

// Template field response
export interface ExerciseTemplateFieldResponse {
  id: number;
  exerciseId: number;
  targetField: string;
  displayName: string | null;
  description: string | null;
  defaultValue: string | null;
  options: string[];
}
