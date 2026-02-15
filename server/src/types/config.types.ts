export interface FileStats {
  size: number;
  created: Date;
  modified: Date;
  accessed: Date;
  isDirectory: boolean;
  isFile: boolean;
}

export interface DatabaseConfig {
  url: string;
  ssl?: boolean;
  poolSize?: number;
  connectionTimeout?: number;
}

export interface ServerConfig {
  port: number;
  env: string;
  corsOrigin: string;
  maxFileSize: string;
  dataDir: string;
  uploadDir: string;
  database: DatabaseConfig;
  jwt?: {
    secret: string;
    expiresIn: string;
  };
  rateLimit?: {
    windowMs: number;
    max: number;
  };
}