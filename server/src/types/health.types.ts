export interface HealthCheckResult {
  status: 'healthy' | 'unhealthy' | 'degraded';
  timestamp: string;
  environment?: string;
  version: string;
  uptime: number;
  database: {
    connected: boolean;
    responseTime?: number;
    error?: string;
  };
  storage: {
    available: boolean;
    freeSpace?: number;
    totalSpace?: number;
    error?: string;
  };
}