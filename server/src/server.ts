import express, { Application, Request, Response } from 'express';
import cors from 'cors';
import helmet from 'helmet';
import rateLimit from 'express-rate-limit';

import fs from 'fs/promises';

import config from '@/config/environment';
import { globalErrorHandler, notFoundHandler } from '@/utils/error-handler';
import { ensureDirectory } from '@/utils/file-utils';
import { prisma } from '@/models';
import { HealthCheckResult } from '@/types';

// Import TypeScript routes
import participantsRoutes from '@/routes/participants';
import sessionsRoutes from '@/routes/sessions';
import exercisesRoutes from '@/routes/exercises';

const app: Application = express();

// Security middleware
app.use(helmet());
app.use(rateLimit({ windowMs: 15 * 60 * 1000, max: 300 }));
app.use(cors({ origin: config.corsOrigin }));
app.use(express.json({ limit: config.maxFileSize }));

// Ensure data directory exists
async function initializeApp(): Promise<void> {
  try {
    await ensureDirectory(config.dataDir);
    await ensureDirectory(config.uploadDir);
    console.log('Data directories initialized successfully');
  } catch (error) {
    console.error('Failed to initialize data directories:', error);
    throw error;
  }
}

// Routes
app.use('/api/participants', participantsRoutes);
app.use('/api/sessions', sessionsRoutes);
app.use('/api/exercises', exercisesRoutes);

// Health check endpoint
app.get('/api/health', async (_req: Request, res: Response) => {
  const healthCheck: HealthCheckResult = {
    status: 'healthy',
    timestamp: new Date().toISOString(),
    version: '1.0.0',
    uptime: process.uptime(),
    database: { connected: false, responseTime: 0 },
    storage: { available: false },
  };

  try {
    const dbStart = Date.now();
    await prisma.$queryRaw`SELECT 1`;
    healthCheck.database.connected = true;
    healthCheck.database.responseTime = Date.now() - dbStart;
  } catch {
    healthCheck.status = 'unhealthy';
    healthCheck.database.error = 'Database unreachable';
  }

  try {
    await fs.access(config.dataDir);
    healthCheck.storage.available = true;
  } catch {
    healthCheck.status = 'unhealthy';
    healthCheck.storage.error = 'Data directory not accessible';
  }

  const statusCode = healthCheck.status === 'healthy' ? 200 : 503;
  res.status(statusCode).json(healthCheck);
});

// Global error handler
app.use(globalErrorHandler);

// 404 handler - must be last
app.use('/*splat', notFoundHandler);

const PORT = config.port;

async function startServer(): Promise<void> {
  try {
    await initializeApp();
    
    app.listen(PORT, () => {
      console.log(`VestiCore Server v2.0 (TypeScript) running on port ${PORT}`);
      console.log(`Environment: ${config.env}`);
      console.log(`Data directory: ${config.dataDir}`);
      console.log(`Upload directory: ${config.uploadDir}`);
      console.log(`Database: ${config.database.url ? 'Connected' : 'File-based mode'}`);
      console.log(`CORS origin: ${config.corsOrigin}`);
    });
  } catch (error) {
    console.error('Failed to start server:', error);
    process.exit(1);
  }
}

// Handle graceful shutdown
process.on('SIGTERM', async () => {
  console.log('SIGTERM received, shutting down gracefully');
  process.exit(0);
});

process.on('SIGINT', async () => {
  console.log('SIGINT received, shutting down gracefully');
  process.exit(0);
});

// Start server if this file is run directly
if (require.main === module) {
  startServer().catch(error => {
    console.error('Failed to start server:', error);
    process.exit(1);
  });
}

export { app };
export default app;