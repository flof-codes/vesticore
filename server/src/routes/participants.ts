import { Router, Request, Response } from 'express';
import { participantsService } from '@/services/participants.service';
import { handleAsyncError } from '@/utils/error-handler';
import { ParticipantQueryParams } from '@/types';

const router = Router();

// Create new participant
router.post('/', handleAsyncError(async (req: Request, res: Response) => {
  const participant = await participantsService.create(req.body);
  res.json({ success: true, participant });
}));

// Get all participants
router.get('/', handleAsyncError(async (req: Request, res: Response) => {
  const participants = await participantsService.getAll(req.query as ParticipantQueryParams);
  res.json({ participants });
}));

// Get participant by ID
router.get('/:id', handleAsyncError(async (req: Request, res: Response) => {
  const participant = await participantsService.getById(req.params.id);
  res.json({ participant });
}));

// Update participant
router.put('/:id', handleAsyncError(async (req: Request, res: Response) => {
  const participant = await participantsService.update(req.params.id, req.body);
  res.json({ success: true, participant });
}));

// Delete participant
router.delete('/:id', handleAsyncError(async (req: Request, res: Response) => {
  await participantsService.delete(req.params.id);
  res.json({ success: true });
}));

export default router;