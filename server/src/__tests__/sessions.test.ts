import request from 'supertest';
import { setupTestDatabase, teardownTestDatabase } from './setup-db';
import fs from 'fs/promises';
import path from 'path';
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
  // Clean up any leftover test session folders
  const sessionsDir = path.join(process.cwd(), 'data', 'sessions');
  try {
    const entries = await fs.readdir(sessionsDir);
    for (const entry of entries) {
      if (entry.startsWith('test-session-')) {
        await fs.rm(path.join(sessionsDir, entry), { recursive: true, force: true });
      }
    }
  } catch {
    // sessions dir may not exist
  }

  await teardownTestDatabase();
});

describe('Sessions API', () => {
  let exerciseId: number;
  let exerciseVersion: number;
  const sessionId = 'test-session-integration-001';

  // Create a prerequisite exercise for session references
  beforeAll(async () => {
    const res = await request(app)
      .post('/api/exercises')
      .send({
        name: 'Exercise for Session Tests',
        deviceConfig: { segments: [{ duration_ms: 5000 }] },
      });
    exerciseId = res.body.exercise.exerciseId;
    exerciseVersion = res.body.exercise.version;
  });

  function buildSessionPayload(overrides: Record<string, unknown> = {}) {
    return {
      id: sessionId,
      recordingStartTime: new Date().toISOString(),
      recordingEndTime: new Date(Date.now() + 5000).toISOString(),
      actualDurationMs: 5000,
      homePosition: { pitch: 0.0, roll: 0.0, yaw: 0.0 },
      deviceInfo: { firmwareVersion: '1.0.0', hardwareVersion: '1.0.0' },
      executedConfig: { segments: [{ duration_ms: 5000 }] },
      exercise: { exerciseId, version: exerciseVersion },
      orientation: [
        { timestamp: 0, pitch: 1.5, roll: 0.5, yaw: -0.3 },
        { timestamp: 100, pitch: 1.6, roll: 0.4, yaw: -0.2 },
        { timestamp: 200, pitch: 1.4, roll: 0.6, yaw: -0.4 },
      ],
      deadzone: [],
      homePositionHistory: [],
      modeTransitions: [],
      consoleLog: [],
      ...overrides,
    };
  }

  it('POST /api/sessions - creates a session', async () => {
    const res = await request(app)
      .post('/api/sessions')
      .send(buildSessionPayload());

    expect(res.status).toBe(201);
    expect(res.body.success).toBe(true);
    expect(res.body.session).toBeDefined();
  });

  it('POST /api/sessions - rejects missing id', async () => {
    const res = await request(app)
      .post('/api/sessions')
      .send(buildSessionPayload({ id: undefined }));

    expect(res.status).toBe(400);
    expect(res.body.success).toBe(false);
  });

  it('POST /api/sessions - rejects empty orientation array', async () => {
    const res = await request(app)
      .post('/api/sessions')
      .send(buildSessionPayload({ id: 'test-session-empty-orient', orientation: [] }));

    expect(res.status).toBe(400);
    expect(res.body.error).toMatch(/orientation/i);
  });

  it('GET /api/sessions - lists sessions', async () => {
    const res = await request(app).get('/api/sessions');

    expect(res.status).toBe(200);
    expect(res.body.sessions).toBeInstanceOf(Array);
    expect(res.body.sessions.length).toBeGreaterThanOrEqual(1);
  });

  it('GET /api/sessions/:sessionId - gets session with sensor data', async () => {
    const res = await request(app).get(`/api/sessions/${sessionId}`);

    expect(res.status).toBe(200);
    expect(res.body.session).toBeDefined();
    expect(res.body.session.orientation).toBeInstanceOf(Array);
    expect(res.body.session.orientation.length).toBe(3);
  });

  it('GET /api/sessions/:sessionId/csv/orientation - returns CSV', async () => {
    const res = await request(app).get(`/api/sessions/${sessionId}/csv/orientation`);

    expect(res.status).toBe(200);
    expect(res.headers['content-type']).toMatch(/text\/csv/);
    expect(res.text).toContain('timestamp');
    expect(res.text).toContain('pitch');
  });

  it('DELETE /api/sessions/:sessionId - deletes session', async () => {
    const res = await request(app).delete(`/api/sessions/${sessionId}`);

    expect(res.status).toBe(200);
    expect(res.body.success).toBe(true);
  });

  it('GET /api/sessions/:sessionId - returns 404 for deleted session', async () => {
    const res = await request(app).get(`/api/sessions/${sessionId}`);

    expect(res.status).toBe(404);
  });
});
