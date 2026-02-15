import { PostgreSqlContainer, StartedPostgreSqlContainer } from '@testcontainers/postgresql';
import { execSync } from 'child_process';

let container: StartedPostgreSqlContainer;

export async function setupTestDatabase(): Promise<string> {
  container = await new PostgreSqlContainer('postgres:15-alpine')
    .withDatabase('vesticore_test')
    .withUsername('test')
    .withPassword('test')
    .start();

  const databaseUrl = container.getConnectionUri();

  // Push schema to the test database (no migration files needed)
  execSync('npx prisma db push --skip-generate', {
    env: { ...process.env, DATABASE_URL: databaseUrl },
    cwd: process.cwd(),
    stdio: 'pipe',
  });

  return databaseUrl;
}

export async function teardownTestDatabase(): Promise<void> {
  if (container) {
    await container.stop();
  }
}
