#!/bin/sh
set -e

echo "=== VestiCore Server Startup ==="

# Note: PostgreSQL readiness is handled by docker-compose health checks
# (depends_on: condition: service_healthy)

# Run database migrations
echo "Running database migrations..."
npx prisma migrate deploy
echo "Migrations applied successfully"

# Start the server
echo "Starting VestiCore server..."
exec npm start
