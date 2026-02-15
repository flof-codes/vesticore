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

describe('GET /api/health', () => {
  it('returns healthy status with expected fields', async () => {
    const res = await request(app).get('/api/health');

    expect(res.status).toBe(200);
    expect(res.body.status).toBe('healthy');
    expect(res.body.version).toBeDefined();
    expect(res.body.uptime).toBeGreaterThanOrEqual(0);
    expect(res.body.timestamp).toBeDefined();
  });
});
