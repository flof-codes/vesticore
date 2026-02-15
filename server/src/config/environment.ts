import { config as dotenvConfig } from 'dotenv';
import { ServerConfig } from '@/types';

dotenvConfig();

const config: ServerConfig = {
  port: parseInt(process.env.PORT || '3000', 10),
  env: process.env.NODE_ENV || 'development',
  corsOrigin: process.env.CORS_ORIGIN || 'http://localhost:3000',
  maxFileSize: process.env.MAX_FILE_SIZE || '50mb',
  dataDir: process.env.DATA_DIR || './data/recordings',
  uploadDir: process.env.UPLOAD_DIR || './data/uploads',
  database: {
    url: process.env.DATABASE_URL!, // Required - validated below
    ssl: process.env.DB_SSL === 'true',
    poolSize: parseInt(process.env.DB_POOL_SIZE || '10', 10),
    connectionTimeout: parseInt(process.env.DB_CONNECTION_TIMEOUT || '60000', 10)
  }
};

// Validate required environment variables
const requiredEnvVars = ['DATABASE_URL'];
const missingEnvVars = requiredEnvVars.filter(envVar => !process.env[envVar]);

if (missingEnvVars.length > 0) {
  throw new Error(
    `Missing required environment variables: ${missingEnvVars.join(', ')}`
  );
}

// Validate port number
if (isNaN(config.port) || config.port < 1 || config.port > 65535) {
  throw new Error('Invalid port number. Must be between 1 and 65535.');
}

// Validate database URL format (both postgres:// and postgresql:// are valid)
if (!config.database.url.startsWith('postgresql://') && !config.database.url.startsWith('postgres://')) {
  throw new Error('Invalid database URL format. Must be a valid PostgreSQL connection string.');
}

export default config;
export { config };