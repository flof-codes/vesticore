/**
 * Exercise Routes
 *
 * REST API endpoints for Exercise domain operations.
 * See docs/vision.md for API design rationale.
 */

import { Router, Request, Response } from 'express';
import { exerciseService } from '@/services/exercise.service';
import { handleAsyncError } from '@/utils/error-handler';
import {
  ExerciseQueryParams,
  ActivityType,
  VisibilityMode,
} from '@/types/exercise.types';

const router = Router();

// Query params interface for type safety
interface ExerciseQueryParamsRaw {
  limit?: string;
  offset?: string;
  activity?: string;
  visibilityMode?: string;
  createdBy?: string;
  search?: string;
  includeTemplates?: string;
}

/**
 * POST /exercises
 * Create a new exercise (auto-assigns exerciseId)
 */
router.post(
  '/',
  handleAsyncError(async (req: Request, res: Response) => {
    const exercise = await exerciseService.create(req.body);
    res.status(201).json({ success: true, exercise });
  })
);

/**
 * GET /exercises
 * List exercises with filtering
 */
router.get(
  '/',
  handleAsyncError(async (req: Request, res: Response) => {
    const query = req.query as ExerciseQueryParamsRaw;

    const params: ExerciseQueryParams = {
      limit: query.limit ? parseInt(query.limit) : undefined,
      offset: query.offset ? parseInt(query.offset) : undefined,
      activity: query.activity as ActivityType | undefined,
      visibilityMode: query.visibilityMode as VisibilityMode | undefined,
      createdBy: query.createdBy,
      search: query.search,
      includeTemplates: query.includeTemplates !== 'false',
    };

    const exercises = await exerciseService.list(params);
    res.json({ exercises });
  })
);

/**
 * GET /exercises/:exerciseId
 * Get latest version of an exercise
 */
router.get(
  '/:exerciseId',
  handleAsyncError(async (req: Request, res: Response) => {
    const exerciseId = parseInt(req.params.exerciseId);
    if (isNaN(exerciseId)) {
      res.status(400).json({ success: false, error: 'Invalid exerciseId' });
      return;
    }

    const exercise = await exerciseService.getLatestVersion(exerciseId);
    res.json({ exercise });
  })
);

/**
 * GET /exercises/:exerciseId/versions
 * Get all versions of an exercise
 */
router.get(
  '/:exerciseId/versions',
  handleAsyncError(async (req: Request, res: Response) => {
    const exerciseId = parseInt(req.params.exerciseId);
    if (isNaN(exerciseId)) {
      res.status(400).json({ success: false, error: 'Invalid exerciseId' });
      return;
    }

    const versions = await exerciseService.getVersionHistory(exerciseId);
    res.json({ versions });
  })
);

/**
 * GET /exercises/:exerciseId/versions/:version
 * Get specific version of an exercise
 */
router.get(
  '/:exerciseId/versions/:version',
  handleAsyncError(async (req: Request, res: Response) => {
    const exerciseId = parseInt(req.params.exerciseId);
    const version = parseInt(req.params.version);

    if (isNaN(exerciseId) || isNaN(version)) {
      res.status(400).json({ success: false, error: 'Invalid exerciseId or version' });
      return;
    }

    const exercise = await exerciseService.getVersion(exerciseId, version);
    res.json({ exercise });
  })
);

/**
 * PUT /exercises/:exerciseId
 * Update an exercise (creates new version if referenced)
 */
router.put(
  '/:exerciseId',
  handleAsyncError(async (req: Request, res: Response) => {
    const exerciseId = parseInt(req.params.exerciseId);
    if (isNaN(exerciseId)) {
      res.status(400).json({ success: false, error: 'Invalid exerciseId' });
      return;
    }

    const exercise = await exerciseService.update(exerciseId, req.body);
    res.json({ success: true, exercise });
  })
);

/**
 * DELETE /exercises/:exerciseId
 * Delete an exercise (all versions)
 */
router.delete(
  '/:exerciseId',
  handleAsyncError(async (req: Request, res: Response) => {
    const exerciseId = parseInt(req.params.exerciseId);
    if (isNaN(exerciseId)) {
      res.status(400).json({ success: false, error: 'Invalid exerciseId' });
      return;
    }

    await exerciseService.delete(exerciseId);
    res.json({ success: true });
  })
);

/**
 * PUT /exercises/:exerciseId/sharing
 * Update visibility settings
 */
router.put(
  '/:exerciseId/sharing',
  handleAsyncError(async (req: Request, res: Response) => {
    const exerciseId = parseInt(req.params.exerciseId);
    if (isNaN(exerciseId)) {
      res.status(400).json({ success: false, error: 'Invalid exerciseId' });
      return;
    }

    const { visibilityMode, sharedWithUserIds } = req.body;
    if (!visibilityMode) {
      res.status(400).json({ success: false, error: 'visibilityMode is required' });
      return;
    }

    const exercise = await exerciseService.updateSharing(
      exerciseId,
      visibilityMode,
      sharedWithUserIds
    );
    res.json({ success: true, exercise });
  })
);

/**
 * POST /exercises/:exerciseId/fork
 * Fork an exercise (create copy with new exerciseId)
 */
router.post(
  '/:exerciseId/fork',
  handleAsyncError(async (req: Request, res: Response) => {
    const exerciseId = parseInt(req.params.exerciseId);
    if (isNaN(exerciseId)) {
      res.status(400).json({ success: false, error: 'Invalid exerciseId' });
      return;
    }

    const exercise = await exerciseService.fork(exerciseId, req.body);
    res.status(201).json({ success: true, exercise });
  })
);

export default router;
