import request from 'supertest';
import { setupTestDatabase, teardownTestDatabase } from './setup-db';
import type { Application } from 'express';

let app: Application;

beforeAll(async () => {
  const databaseUrl = await setupTestDatabase();
  process.env.DATABASE_URL = databaseUrl;

  // Reset modules so PrismaClient picks up the new DATABASE_URL
  jest.resetModules();
  const serverModule = await import('../server');
  app = serverModule.app;
}, 60000);

afterAll(async () => {
  await teardownTestDatabase();
});

describe('Participants API', () => {
  let participantId: string;

  it('POST /api/participants - creates a participant', async () => {
    const res = await request(app)
      .post('/api/participants')
      .send({ name: 'Test User', email: 'test@example.com', notes: 'Test participant' });

    expect(res.status).toBe(200);
    expect(res.body.success).toBe(true);
    expect(res.body.participant.name).toBe('Test User');
    expect(res.body.participant.email).toBe('test@example.com');
    participantId = res.body.participant.id;
  });

  it('GET /api/participants - lists participants', async () => {
    const res = await request(app).get('/api/participants');

    expect(res.status).toBe(200);
    expect(res.body.participants).toBeInstanceOf(Array);
    expect(res.body.participants.length).toBeGreaterThanOrEqual(1);
  });

  it('GET /api/participants/:id - gets participant by ID', async () => {
    const res = await request(app).get(`/api/participants/${participantId}`);

    expect(res.status).toBe(200);
    expect(res.body.participant.name).toBe('Test User');
  });

  it('PUT /api/participants/:id - updates participant', async () => {
    const res = await request(app)
      .put(`/api/participants/${participantId}`)
      .send({ name: 'Updated User' });

    expect(res.status).toBe(200);
    expect(res.body.participant.name).toBe('Updated User');
  });

  it('DELETE /api/participants/:id - deletes participant', async () => {
    const res = await request(app).delete(`/api/participants/${participantId}`);

    expect(res.status).toBe(200);
    expect(res.body.success).toBe(true);
  });
});
