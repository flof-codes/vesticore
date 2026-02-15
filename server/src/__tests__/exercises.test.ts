import request from 'supertest';
import { setupTestDatabase, teardownTestDatabase } from './setup-db';
import type { Application } from 'express';

let app: Application;

beforeAll(async () => {
  const databaseUrl = await setupTestDatabase();
  process.env.DATABASE_URL = databaseUrl;

  jest.resetModules();
  const serverModule = await import('../server');
  app = serverModule.app;
}, 60000);

afterAll(async () => {
  await teardownTestDatabase();
});

describe('Exercises API', () => {
  let exerciseId: number;

  const validExercise = {
    name: 'Test Balance Exercise',
    description: 'A test exercise for integration tests',
    deviceConfig: {
      segments: [{ duration_ms: 10000, audio: { enabled: false }, haptic: { enabled: false } }],
    },
  };

  it('POST /api/exercises - creates an exercise with defaults', async () => {
    const res = await request(app)
      .post('/api/exercises')
      .send(validExercise);

    expect(res.status).toBe(201);
    expect(res.body.success).toBe(true);
    expect(res.body.exercise.name).toBe('Test Balance Exercise');
    expect(res.body.exercise.version).toBe(1);
    expect(res.body.exercise.activity).toBe('BALANCE');
    expect(res.body.exercise.visibilityMode).toBe('PRIVATE');
    expect(res.body.exercise.exerciseId).toBeDefined();
    exerciseId = res.body.exercise.exerciseId;
  });

  it('POST /api/exercises - creates an exercise with template fields', async () => {
    const res = await request(app)
      .post('/api/exercises')
      .send({
        name: 'Template Exercise',
        deviceConfig: { segments: [] },
        templateFields: [
          { targetField: 'stance', displayName: 'Stance', defaultValue: 'twoFeet' },
        ],
      });

    expect(res.status).toBe(201);
    expect(res.body.exercise.templateFields).toHaveLength(1);
    expect(res.body.exercise.templateFields[0].targetField).toBe('stance');
    expect(res.body.exercise.isTemplate).toBe(true);
  });

  it('GET /api/exercises - lists exercises', async () => {
    const res = await request(app).get('/api/exercises');

    expect(res.status).toBe(200);
    expect(res.body.exercises).toBeInstanceOf(Array);
    expect(res.body.exercises.length).toBeGreaterThanOrEqual(2);
  });

  it('GET /api/exercises/:exerciseId - gets latest version', async () => {
    const res = await request(app).get(`/api/exercises/${exerciseId}`);

    expect(res.status).toBe(200);
    expect(res.body.exercise.exerciseId).toBe(exerciseId);
    expect(res.body.exercise.name).toBe('Test Balance Exercise');
  });

  it('GET /api/exercises/:exerciseId/versions - gets version history', async () => {
    const res = await request(app).get(`/api/exercises/${exerciseId}/versions`);

    expect(res.status).toBe(200);
    expect(res.body.versions).toBeInstanceOf(Array);
    expect(res.body.versions.length).toBe(1);
    expect(res.body.versions[0].version).toBe(1);
  });

  it('PUT /api/exercises/:exerciseId - updates exercise', async () => {
    const res = await request(app)
      .put(`/api/exercises/${exerciseId}`)
      .send({ name: 'Updated Exercise Name' });

    expect(res.status).toBe(200);
    expect(res.body.success).toBe(true);
    expect(res.body.exercise.name).toBe('Updated Exercise Name');
  });

  it('PUT /api/exercises/:exerciseId/sharing - updates visibility', async () => {
    const res = await request(app)
      .put(`/api/exercises/${exerciseId}/sharing`)
      .send({ visibilityMode: 'PUBLIC' });

    expect(res.status).toBe(200);
    expect(res.body.exercise.visibilityMode).toBe('PUBLIC');
  });

  it('POST /api/exercises/:exerciseId/fork - forks an exercise', async () => {
    const res = await request(app)
      .post(`/api/exercises/${exerciseId}/fork`)
      .send({ newName: 'Forked Exercise' });

    expect(res.status).toBe(201);
    expect(res.body.exercise.name).toBe('Forked Exercise');
    expect(res.body.exercise.version).toBe(1);
    expect(res.body.exercise.visibilityMode).toBe('PRIVATE');
    expect(res.body.exercise.forkedFromExerciseId).toBe(exerciseId);
    expect(res.body.exercise.exerciseId).not.toBe(exerciseId);
  });

  it('DELETE /api/exercises/:exerciseId - deletes exercise', async () => {
    const res = await request(app).delete(`/api/exercises/${exerciseId}`);

    expect(res.status).toBe(200);
    expect(res.body.success).toBe(true);
  });

  it('GET /api/exercises/:exerciseId - returns 404 for deleted exercise', async () => {
    const res = await request(app).get(`/api/exercises/${exerciseId}`);

    expect(res.status).toBe(404);
  });

  it('GET /api/exercises/abc - returns 400 for invalid ID', async () => {
    const res = await request(app).get('/api/exercises/abc');

    expect(res.status).toBe(400);
  });
});
