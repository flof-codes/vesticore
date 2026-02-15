import { Prisma, Participant } from '@prisma/client';
import { prisma } from '@/models';
import { AppError } from '@/utils/error-handler';
import { ParticipantQueryParams } from '@/types';

interface CreateParticipantData {
  name: string;
  email?: string;
  notes?: string;
  createdBy?: string;
}

interface UpdateParticipantData {
  name?: string;
  email?: string;
  notes?: string;
  modifiedBy?: string;
}

class ParticipantsService {
  async create(participantData: CreateParticipantData): Promise<Participant> {
    const { name, email, notes, createdBy } = participantData;

    return await prisma.participant.create({
      data: {
        name,
        email,
        notes,
        createdBy
      }
    });
  }

  async getAll(filters: ParticipantQueryParams = {}): Promise<Participant[]> {
    const { limit = 50, offset = 0 } = filters;

    return await prisma.participant.findMany({
      orderBy: { createdAt: 'desc' as const },
      take: Number(limit),
      skip: Number(offset)
    });
  }

  async getById(id: string): Promise<Participant> {
    const participant = await prisma.participant.findUnique({
      where: { id }
    });

    if (!participant) {
      throw new AppError('Participant not found', 404);
    }

    return participant;
  }

  async update(id: string, updateData: UpdateParticipantData): Promise<Participant> {
    const { name, email, notes } = updateData;

    try {
      return await prisma.participant.update({
        where: { id },
        data: {
          name,
          email,
          notes,
          updatedAt: new Date()
        }
      });
    } catch (error: unknown) {
      if (error instanceof Prisma.PrismaClientKnownRequestError && error.code === 'P2025') {
        throw new AppError('Participant not found', 404);
      }
      throw error;
    }
  }

  async delete(id: string): Promise<void> {
    try {
      await prisma.participant.delete({
        where: { id }
      });
    } catch (error: unknown) {
      if (error instanceof Prisma.PrismaClientKnownRequestError && error.code === 'P2025') {
        throw new AppError('Participant not found', 404);
      }
      throw error;
    }
  }

  async findOrCreate(participantId: string, name?: string | null): Promise<Participant> {
    // First try to find existing participant
    let participant = await prisma.participant.findUnique({
      where: { id: participantId }
    });

    if (!participant) {
      // Create new participant if not found
      participant = await prisma.participant.create({
        data: {
          id: participantId,
          name: name || participantId
        }
      });
    }

    return participant;
  }
}

export const participantsService = new ParticipantsService();
export default participantsService;