import { Router, Request, Response } from 'express';
import { sessionService } from '@/services/session.service';
import { SessionCreateRequest } from '@/types/session.types';
import { handleAsyncError, AppError } from '@/utils/error-handler';

const router = Router();

// List all sessions (returns full data for each session)
router.get('/', handleAsyncError(async (req: Request, res: Response): Promise<void> => {
  const limit = parseInt(req.query.limit as string) || 100;
  const offset = parseInt(req.query.offset as string) || 0;

  const sessions = await sessionService.getAll({ limit, offset });

  res.json({
    success: true,
    sessions,
  });
}));

// Create session with new Session format (aligned with class-diagram.md)
router.post('/', handleAsyncError(async (req: Request, res: Response): Promise<void> => {
  const session: SessionCreateRequest = req.body;

  // Validate required fields
  if (!session.id || typeof session.id !== 'string') {
    res.status(400).json({
      success: false,
      error: 'Missing required field: id (must be string)'
    });
    return;
  }

  // Validate timing fields
  if (!session.recordingStartTime) {
    res.status(400).json({
      success: false,
      error: 'Missing required field: recordingStartTime'
    });
    return;
  }

  if (!session.recordingEndTime) {
    res.status(400).json({
      success: false,
      error: 'Missing required field: recordingEndTime'
    });
    return;
  }

  if (typeof session.actualDurationMs !== 'number') {
    res.status(400).json({
      success: false,
      error: 'Missing required field: actualDurationMs (must be number)'
    });
    return;
  }

  // Validate homePosition
  if (!session.homePosition || typeof session.homePosition !== 'object') {
    res.status(400).json({
      success: false,
      error: 'Missing required field: homePosition (must be object with pitch, roll, yaw)'
    });
    return;
  }

  if (typeof session.homePosition.pitch !== 'number' ||
      typeof session.homePosition.roll !== 'number' ||
      typeof session.homePosition.yaw !== 'number') {
    res.status(400).json({
      success: false,
      error: 'Invalid homePosition format. Must have: pitch (number), roll (number), yaw (number)'
    });
    return;
  }

  // Validate deviceInfo
  if (!session.deviceInfo || typeof session.deviceInfo !== 'object') {
    res.status(400).json({
      success: false,
      error: 'Missing required field: deviceInfo (must be object with firmwareVersion, hardwareVersion)'
    });
    return;
  }

  if (typeof session.deviceInfo.firmwareVersion !== 'string' ||
      typeof session.deviceInfo.hardwareVersion !== 'string') {
    res.status(400).json({
      success: false,
      error: 'Invalid deviceInfo format. Must have: firmwareVersion (string), hardwareVersion (string)'
    });
    return;
  }

  // Validate executedConfig
  if (!session.executedConfig) {
    res.status(400).json({
      success: false,
      error: 'Missing required field: executedConfig'
    });
    return;
  }

  // Validate orientation samples (required)
  if (!session.orientation || !Array.isArray(session.orientation)) {
    res.status(400).json({
      success: false,
      error: 'Missing required field: orientation (must be array)'
    });
    return;
  }

  if (session.orientation.length === 0) {
    res.status(400).json({
      success: false,
      error: 'Orientation array cannot be empty'
    });
    return;
  }

  // Validate sample structure
  const firstSample = session.orientation[0];
  if (typeof firstSample.timestamp !== 'number' ||
      typeof firstSample.pitch !== 'number' ||
      typeof firstSample.roll !== 'number' ||
      typeof firstSample.yaw !== 'number') {
    res.status(400).json({
      success: false,
      error: 'Invalid orientation sample format. Each sample must have: timestamp (number), pitch (number), roll (number), yaw (number)'
    });
    return;
  }

  try {
    const result = await sessionService.createSession(session);

    res.status(201).json({
      success: true,
      session: result
    });
  } catch (error: unknown) {
    console.error('Error creating session:', error);
    res.status(500).json({
      success: false,
      error: 'Failed to create session',
      message: error instanceof Error ? error.message : 'Unknown error'
    });
  }
}));

// Get session by sessionId (returns full data including sensor data)
router.get('/:sessionId', handleAsyncError(async (req: Request, res: Response) => {
  const { sessionId } = req.params;

  const session = await sessionService.getSession(sessionId);

  if (!session) {
    res.status(404).json({
      success: false,
      error: 'Session not found'
    });
    return;
  }

  res.json({
    success: true,
    session
  });
}));

// Get orientation CSV data for a session
router.get('/:sessionId/csv/orientation', handleAsyncError(async (req: Request, res: Response) => {
  const { sessionId } = req.params;

  try {
    const csvData = await sessionService.getOrientationCsv(sessionId);

    res.setHeader('Content-Type', 'text/csv');
    res.setHeader('Content-Disposition', `attachment; filename="${sessionId}_orientation.csv"`);
    res.send(csvData);
  } catch (error: unknown) {
    if (error instanceof AppError && error.statusCode === 404) {
      res.status(404).json({
        success: false,
        error: 'CSV file not found',
        message: error instanceof Error ? error.message : 'Unknown error'
      });
    } else {
      res.status(500).json({
        success: false,
        error: 'Failed to retrieve CSV data',
        message: error instanceof Error ? error.message : 'Unknown error'
      });
    }
  }
}));

// Get deadzone CSV data for a session
router.get('/:sessionId/csv/deadzone', handleAsyncError(async (req: Request, res: Response) => {
  const { sessionId } = req.params;

  try {
    const csvData = await sessionService.getDeadzoneCsv(sessionId);

    res.setHeader('Content-Type', 'text/csv');
    res.setHeader('Content-Disposition', `attachment; filename="${sessionId}_deadzone.csv"`);
    res.send(csvData);
  } catch (error: unknown) {
    if (error instanceof AppError && error.statusCode === 404) {
      res.status(404).json({
        success: false,
        error: error.message
      });
    } else {
      res.status(500).json({
        success: false,
        error: 'Failed to retrieve CSV data',
        message: error instanceof Error ? error.message : 'Unknown error'
      });
    }
  }
}));

// Get home position CSV data for a session
router.get('/:sessionId/csv/home', handleAsyncError(async (req: Request, res: Response) => {
  const { sessionId } = req.params;

  try {
    const csvData = await sessionService.getHomePositionCsv(sessionId);

    res.setHeader('Content-Type', 'text/csv');
    res.setHeader('Content-Disposition', `attachment; filename="${sessionId}_home.csv"`);
    res.send(csvData);
  } catch (error: unknown) {
    if (error instanceof AppError && error.statusCode === 404) {
      res.status(404).json({
        success: false,
        error: error.message
      });
    } else {
      res.status(500).json({
        success: false,
        error: 'Failed to retrieve CSV data',
        message: error instanceof Error ? error.message : 'Unknown error'
      });
    }
  }
}));

// Get mode transitions CSV data for a session
router.get('/:sessionId/csv/modes', handleAsyncError(async (req: Request, res: Response) => {
  const { sessionId } = req.params;

  try {
    const csvData = await sessionService.getModeTransitionsCsv(sessionId);

    res.setHeader('Content-Type', 'text/csv');
    res.setHeader('Content-Disposition', `attachment; filename="${sessionId}_modes.csv"`);
    res.send(csvData);
  } catch (error: unknown) {
    if (error instanceof AppError && error.statusCode === 404) {
      res.status(404).json({
        success: false,
        error: error.message
      });
    } else {
      res.status(500).json({
        success: false,
        error: 'Failed to retrieve CSV data',
        message: error instanceof Error ? error.message : 'Unknown error'
      });
    }
  }
}));

// Get console log CSV data for a session
router.get('/:sessionId/csv/console', handleAsyncError(async (req: Request, res: Response) => {
  const { sessionId } = req.params;

  try {
    const csvData = await sessionService.getConsoleCsv(sessionId);

    res.setHeader('Content-Type', 'text/csv');
    res.setHeader('Content-Disposition', `attachment; filename="${sessionId}_console.csv"`);
    res.send(csvData);
  } catch (error: unknown) {
    if (error instanceof AppError && error.statusCode === 404) {
      res.status(404).json({
        success: false,
        error: error.message
      });
    } else {
      res.status(500).json({
        success: false,
        error: 'Failed to retrieve CSV data',
        message: error instanceof Error ? error.message : 'Unknown error'
      });
    }
  }
}));

// Delete session
router.delete('/:sessionId', handleAsyncError(async (req: Request, res: Response) => {
  const { sessionId } = req.params;

  try {
    await sessionService.delete(sessionId);

    res.json({
      success: true,
      message: 'Session deleted successfully'
    });
  } catch (error: unknown) {
    if (error instanceof AppError && error.statusCode === 404) {
      res.status(404).json({
        success: false,
        error: 'Session not found'
      });
    } else {
      res.status(500).json({
        success: false,
        error: 'Failed to delete session',
        message: error instanceof Error ? error.message : 'Unknown error'
      });
    }
  }
}));

export default router;
